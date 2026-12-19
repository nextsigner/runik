package org.unikode.runik;

import android.annotation.SuppressLint;
import android.bluetooth.BluetoothAdapter;
import android.bluetooth.BluetoothDevice;
import android.bluetooth.BluetoothGatt;
import android.bluetooth.BluetoothGattCallback;
import android.bluetooth.BluetoothGattCharacteristic;
import android.bluetooth.BluetoothGattDescriptor;
import android.bluetooth.BluetoothGattService;
import android.bluetooth.BluetoothManager;
import android.bluetooth.BluetoothProfile;
import android.bluetooth.le.BluetoothLeScanner;
import android.bluetooth.le.ScanCallback;
import android.bluetooth.le.ScanRecord;
import android.bluetooth.le.ScanResult;
import android.content.Context;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import android.util.Log;

import java.nio.charset.StandardCharsets;
import java.util.Arrays;
import java.util.LinkedHashMap;
import java.util.Locale;
import java.util.Map;
import java.util.UUID;
import java.util.concurrent.LinkedBlockingQueue;
import java.util.concurrent.TimeUnit;

// Bluetooth de bajo consumo para el plugin runik-conexion-plugin. Está acá porque Android contesta a
// una clase Java y un plugin no puede traerla. El plugin la usa por JNI: no cambiar las firmas.
//
// Las operaciones (suscribir, leer, escribir) esperan la respuesta: llamarlas fuera del hilo principal.
// Devuelven null si salieron bien, o el motivo. Lo que llega se saca con esperar().
@SuppressLint("MissingPermission")   // los pide el plugin antes de llamar
@SuppressWarnings("deprecation")     // las llamadas viejas hacen falta hasta Android 12
public class Ble extends BluetoothGattCallback
{
    private static final String TAG = "RunikBle";
    private static final String CORTADA = "Se cortó la conexión BLE";
    private static final String BASE = "-0000-1000-8000-00805f9b34fb";
    private static final UUID AVISOS = UUID.fromString("00002902" + BASE);

    private static BluetoothAdapter adaptador(Context ctx)
    {
        BluetoothManager m = (BluetoothManager) ctx.getSystemService(Context.BLUETOOTH_SERVICE);
        return m == null ? null : m.getAdapter();
    }

    // ---------- Búsqueda ----------

    private static final Map<String, String> encontrados = new LinkedHashMap<>();
    private static BluetoothLeScanner buscador;
    private static ScanCallback respuesta;
    private static String falla;

    public static String buscar(Context ctx)
    {
        pararBusqueda();
        synchronized (encontrados) {
            encontrados.clear();
            falla = null;
        }
        try {
            BluetoothAdapter a = adaptador(ctx);
            if (a == null || !a.isEnabled())
                return "El Bluetooth está apagado";
            buscador = a.getBluetoothLeScanner();
            if (buscador == null)
                return "Este equipo no puede buscar aparatos BLE";
            respuesta = new ScanCallback() {
                @Override
                public void onScanResult(int tipo, ScanResult r)
                {
                    ScanRecord datos = r.getScanRecord();
                    String nombre = datos == null ? null : datos.getDeviceName();
                    nombre = nombre == null ? "" : nombre.replaceAll("[\\t\\r\\n]", " ").trim();
                    synchronized (encontrados) {
                        String mac = r.getDevice().getAddress();
                        String antes = encontrados.get(mac);
                        if (antes == null || !nombre.isEmpty())
                            encontrados.put(mac, nombre);
                    }
                }

                @Override
                public void onScanFailed(int codigo)
                {
                    synchronized (encontrados) {
                        falla = "No se pudo buscar aparatos BLE (código " + codigo + ")";
                    }
                }
            };
            buscador.startScan(respuesta);
            return null;
        } catch (Throwable e) {
            Log.w(TAG, "buscar: " + e);
            return "No se pudo buscar aparatos BLE. " + e.getMessage();
        }
    }

    public static void pararBusqueda()
    {
        try {
            if (buscador != null && respuesta != null)
                buscador.stopScan(respuesta);
        } catch (Throwable e) {
            Log.w(TAG, "pararBusqueda: " + e);
        }
        buscador = null;
        respuesta = null;
    }

    public static String errorBusqueda()
    {
        synchronized (encontrados) {
            return falla;
        }
    }

    // Un renglón por aparato: dirección, tabulador, nombre
    public static String encontrados()
    {
        StringBuilder s = new StringBuilder();
        synchronized (encontrados) {
            for (Map.Entry<String, String> e : encontrados.entrySet())
                s.append(e.getKey()).append('\t').append(e.getValue()).append('\n');
        }
        return s.toString();
    }

    // ---------- Conexión ----------

    private static final int LISTO = 1;     // + lista de características, una por renglón
    private static final int VALOR = 2;     // + largo del nombre, nombre, datos
    private static final int FIN = 4;       // + motivo

    private final LinkedBlockingQueue<byte[]> sucesos = new LinkedBlockingQueue<>();
    private final Handler reloj = new Handler(Looper.getMainLooper());
    private final Object turno = new Object();      // una operación a la vez
    private final Object llave = new Object();
    private BluetoothGatt gatt;
    private boolean buscoServicios = false;
    private boolean listo = false;
    private boolean cerrado = false;
    private int largo = 20;                         // lo que entra en cada envío
    private boolean esperando = false;
    private int resultado = 0;

    public String conectar(Context ctx, String mac)
    {
        try {
            BluetoothDevice d = adaptador(ctx).getRemoteDevice(mac);
            synchronized (llave) {
                if (cerrado)
                    return "Cancelado";
                gatt = d.connectGatt(ctx, false, this, BluetoothDevice.TRANSPORT_LE);
                return gatt == null ? "No se pudo conectar" : null;
            }
        } catch (Throwable e) {
            Log.w(TAG, "conectar: " + e);
            return "No se pudo conectar. " + e.getMessage();
        }
    }

    // Lo próximo que llegó, o null si en ese tiempo no llegó nada
    public byte[] esperar(int ms)
    {
        try {
            return sucesos.poll(ms, TimeUnit.MILLISECONDS);
        } catch (InterruptedException e) {
            return null;
        }
    }

    public void cerrar()
    {
        BluetoothGatt g;
        synchronized (llave) {
            cerrado = true;
            esperando = false;
            resultado = -1;
            g = gatt;
            gatt = null;
            llave.notifyAll();
        }
        reloj.removeCallbacksAndMessages(null);
        if (g != null) {
            try {
                g.disconnect();
                g.close();
            } catch (Throwable e) {
                Log.w(TAG, "cerrar: " + e);
            }
        }
    }

    public String suscribir(String cual, boolean si)
    {
        synchronized (turno) {
            BluetoothGatt g = actual();
            BluetoothGattCharacteristic c = g == null ? null : caracteristica(g, cual);
            if (c == null)
                return g == null ? CORTADA : "El aparato no tiene " + cual;
            int p = c.getProperties();
            boolean avisa = (p & BluetoothGattCharacteristic.PROPERTY_NOTIFY) != 0;
            if (!avisa && (p & BluetoothGattCharacteristic.PROPERTY_INDICATE) == 0)
                return "Esa característica no avisa cambios";
            if (!g.setCharacteristicNotification(c, si))
                return "No se pudo suscribir";
            BluetoothGattDescriptor d = c.getDescriptor(AVISOS);
            if (d == null)
                return null;     // algunos avisan sin que se lo pidan
            byte[] v = !si ? BluetoothGattDescriptor.DISABLE_NOTIFICATION_VALUE
                           : avisa ? BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE
                                   : BluetoothGattDescriptor.ENABLE_INDICATION_VALUE;
            empezar();
            boolean salio;
            if (Build.VERSION.SDK_INT >= 33) {
                salio = g.writeDescriptor(d, v) == 0;
            } else {
                d.setValue(v);
                salio = g.writeDescriptor(d);
            }
            return terminar(salio, "No se pudo suscribir");
        }
    }

    public String leer(String cual)
    {
        synchronized (turno) {
            BluetoothGatt g = actual();
            BluetoothGattCharacteristic c = g == null ? null : caracteristica(g, cual);
            if (c == null)
                return g == null ? CORTADA : "El aparato no tiene " + cual;
            empezar();
            return terminar(g.readCharacteristic(c), "No se pudo leer");
        }
    }

    public String escribir(String cual, byte[] datos)
    {
        synchronized (turno) {
            BluetoothGatt g = actual();
            BluetoothGattCharacteristic c = g == null ? null : caracteristica(g, cual);
            if (c == null)
                return g == null ? CORTADA : "El aparato no tiene " + cual;
            int p = c.getProperties();
            int modo = (p & BluetoothGattCharacteristic.PROPERTY_WRITE) != 0
                    ? BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT
                    : BluetoothGattCharacteristic.WRITE_TYPE_NO_RESPONSE;
            int paso;
            synchronized (llave) {
                paso = largo;
            }
            for (int i = 0; i < datos.length; i += paso) {
                byte[] parte = Arrays.copyOfRange(datos, i, Math.min(datos.length, i + paso));
                empezar();
                boolean salio;
                if (Build.VERSION.SDK_INT >= 33) {
                    salio = g.writeCharacteristic(c, parte, modo) == 0;
                } else {
                    c.setWriteType(modo);
                    c.setValue(parte);
                    salio = g.writeCharacteristic(c);
                }
                String e = terminar(salio, "No se pudo escribir");
                if (e != null)
                    return e;
            }
            return null;
        }
    }

    private BluetoothGatt actual()
    {
        synchronized (llave) {
            return gatt;
        }
    }

    private void empezar()
    {
        synchronized (llave) {
            esperando = !cerrado;
            resultado = cerrado ? -1 : 0;
        }
    }

    // Espera la respuesta de Android a la operación que se acaba de pedir
    private String terminar(boolean salio, String motivo)
    {
        synchronized (llave) {
            if (!salio) {
                esperando = false;
                return cerrado ? CORTADA : motivo;
            }
            long hasta = System.nanoTime() + 10000L * 1000000L;
            while (esperando) {
                long falta = (hasta - System.nanoTime()) / 1000000L;
                if (falta <= 0) {
                    esperando = false;
                    return motivo + ": el aparato no respondió";
                }
                try {
                    llave.wait(falta);
                } catch (InterruptedException e) {
                    esperando = false;
                    return motivo;
                }
            }
            if (resultado == 0)
                return null;
            return resultado < 0 ? CORTADA : motivo + " (código " + resultado + ")";
        }
    }

    private void respondio(int codigo)
    {
        synchronized (llave) {
            if (!esperando)
                return;
            esperando = false;
            resultado = codigo;
            llave.notifyAll();
        }
    }

    // "180D/2A37", "2A37" o los identificadores completos. Puede traer las propiedades después de un espacio.
    private static BluetoothGattCharacteristic caracteristica(BluetoothGatt g, String cual)
    {
        try {
            String[] partes = cual.trim().split(" ")[0].split("/");
            UUID c = uuid(partes[partes.length - 1]);
            UUID s = partes.length > 1 ? uuid(partes[0]) : null;
            for (BluetoothGattService servicio : g.getServices()) {
                if (s != null && !s.equals(servicio.getUuid()))
                    continue;
                BluetoothGattCharacteristic r = servicio.getCharacteristic(c);
                if (r != null)
                    return r;
            }
        } catch (IllegalArgumentException e) {
            Log.w(TAG, "Identificador no válido: " + cual);
        }
        return null;
    }

    private static UUID uuid(String t)
    {
        if (t.length() == 4)
            t = "0000" + t;
        return UUID.fromString(t.length() == 8 ? t + BASE : t);
    }

    private static String nombre(BluetoothGattCharacteristic c)
    {
        return (c.getService().getUuid() + "/" + c.getUuid()).toLowerCase(Locale.ROOT);
    }

    private static byte[] armar(int tipo, String texto)
    {
        byte[] t = texto.getBytes(StandardCharsets.UTF_8);
        byte[] r = new byte[t.length + 1];
        r[0] = (byte) tipo;
        System.arraycopy(t, 0, r, 1, t.length);
        return r;
    }

    private void llego(BluetoothGattCharacteristic c, byte[] datos)
    {
        byte[] n = nombre(c).getBytes(StandardCharsets.US_ASCII);
        int cuanto = datos == null ? 0 : datos.length;
        byte[] r = new byte[2 + n.length + cuanto];
        r[0] = VALOR;
        r[1] = (byte) n.length;
        System.arraycopy(n, 0, r, 2, n.length);
        if (cuanto > 0)
            System.arraycopy(datos, 0, r, 2 + n.length, cuanto);
        sucesos.add(r);
    }

    private void buscarServicios(BluetoothGatt g)
    {
        synchronized (llave) {
            if (buscoServicios || cerrado)
                return;
            buscoServicios = true;
        }
        if (!g.discoverServices())
            sucesos.add(armar(FIN, "No se pudieron leer los servicios del aparato BLE"));
    }

    // ---------- Respuestas de Android ----------

    @Override
    public void onConnectionStateChange(final BluetoothGatt g, int codigo, int estado)
    {
        if (codigo == BluetoothGatt.GATT_SUCCESS && estado == BluetoothProfile.STATE_CONNECTED) {
            // Paquetes más grandes. Si el aparato no contesta, se sigue igual.
            if (g.requestMtu(247)) {
                reloj.postDelayed(new Runnable() {
                    @Override
                    public void run()
                    {
                        buscarServicios(g);
                    }
                }, 2000);
            } else {
                buscarServicios(g);
            }
        } else if (estado != BluetoothProfile.STATE_CONNECTED || codigo != BluetoothGatt.GATT_SUCCESS) {
            boolean estaba;
            synchronized (llave) {
                estaba = listo;
            }
            respondio(-1);
            sucesos.add(armar(FIN, estaba ? CORTADA
                    : "No se pudo conectar con el aparato BLE (código " + codigo + ")"));
        }
    }

    @Override
    public void onMtuChanged(BluetoothGatt g, int mtu, int codigo)
    {
        if (codigo == BluetoothGatt.GATT_SUCCESS) {
            synchronized (llave) {
                largo = Math.max(20, Math.min(mtu - 3, 512));
            }
        }
        buscarServicios(g);
    }

    @Override
    public void onServicesDiscovered(BluetoothGatt g, int codigo)
    {
        if (codigo != BluetoothGatt.GATT_SUCCESS) {
            sucesos.add(armar(FIN, "No se pudieron leer los servicios del aparato BLE"));
            return;
        }
        StringBuilder s = new StringBuilder();
        for (BluetoothGattService servicio : g.getServices()) {
            for (BluetoothGattCharacteristic c : servicio.getCharacteristics()) {
                int p = c.getProperties();
                s.append(nombre(c)).append(' ');
                if ((p & BluetoothGattCharacteristic.PROPERTY_READ) != 0)
                    s.append("leer,");
                if ((p & (BluetoothGattCharacteristic.PROPERTY_WRITE
                        | BluetoothGattCharacteristic.PROPERTY_WRITE_NO_RESPONSE)) != 0)
                    s.append("escribir,");
                if ((p & (BluetoothGattCharacteristic.PROPERTY_NOTIFY
                        | BluetoothGattCharacteristic.PROPERTY_INDICATE)) != 0)
                    s.append("suscribir,");
                if (s.charAt(s.length() - 1) == ',')
                    s.setLength(s.length() - 1);
                s.append('\n');
            }
        }
        synchronized (llave) {
            listo = true;
        }
        sucesos.add(armar(LISTO, s.toString()));
    }

    @Override
    public void onCharacteristicWrite(BluetoothGatt g, BluetoothGattCharacteristic c, int codigo)
    {
        respondio(codigo);
    }

    @Override
    public void onDescriptorWrite(BluetoothGatt g, BluetoothGattDescriptor d, int codigo)
    {
        respondio(codigo);
    }

    // De cada par, Android 13 o más nuevo llama a la primera y los anteriores a la segunda
    @Override
    public void onCharacteristicRead(BluetoothGatt g, BluetoothGattCharacteristic c, byte[] datos, int codigo)
    {
        if (codigo == BluetoothGatt.GATT_SUCCESS)
            llego(c, datos);
        respondio(codigo);
    }

    @Override
    public void onCharacteristicRead(BluetoothGatt g, BluetoothGattCharacteristic c, int codigo)
    {
        onCharacteristicRead(g, c, c.getValue(), codigo);
    }

    @Override
    public void onCharacteristicChanged(BluetoothGatt g, BluetoothGattCharacteristic c, byte[] datos)
    {
        llego(c, datos);
    }

    @Override
    public void onCharacteristicChanged(BluetoothGatt g, BluetoothGattCharacteristic c)
    {
        llego(c, c.getValue());
    }
}
