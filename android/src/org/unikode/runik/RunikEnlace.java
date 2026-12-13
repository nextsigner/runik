package org.unikode.runik;

import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.os.Bundle;

// Recibe los enlaces de Runik, por ejemplo:
//     runik://git=https://github.com/nextsigner/movete
// - Al tocar el enlace (ACTION_VIEW, esquema runik://).
// - Al compartir un mensaje con el enlace hacia Runik (ACTION_SEND de texto),
//   por ejemplo desde WhatsApp: mantener apretado el mensaje → Compartir → Runik.
// Guarda el pedido ("git=https://...") y abre Runik. En QML el Timer de Main.qml
// lo toma con unikObj.tomarEnlace() y actualiza y abre la app.
public class RunikEnlace extends Activity
{
    private static final String PREFS = "runik_enlaces";
    private static final String CLAVE = "pendiente";

    @Override
    protected void onCreate(Bundle savedInstanceState)
    {
        super.onCreate(savedInstanceState);
        String pedido = extraer(getIntent());
        if (pedido != null) {
            getSharedPreferences(PREFS, Context.MODE_PRIVATE).edit().putString(CLAVE, pedido).commit();
        }
        Intent abrir = getPackageManager().getLaunchIntentForPackage(getPackageName());
        if (abrir != null) {
            abrir.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            startActivity(abrir);
        }
        finish();
    }

    // Busca "runik://..." en el enlace o en el texto compartido y devuelve lo
    // que sigue ("git=https://github.com/..."), o null si no sirve.
    static String extraer(Intent it)
    {
        if (it == null) return null;
        String texto = null;
        if (Intent.ACTION_VIEW.equals(it.getAction())) {
            texto = it.getDataString();
        } else if (Intent.ACTION_SEND.equals(it.getAction())) {
            CharSequence cs = it.getCharSequenceExtra(Intent.EXTRA_TEXT);
            if (cs != null) texto = cs.toString();
        }
        if (texto == null) return null;
        int i = texto.toLowerCase().indexOf("runik://");
        if (i < 0) return null;
        String resto = texto.substring(i + 8);
        // Hasta el primer espacio o salto de línea
        int fin = 0;
        while (fin < resto.length() && !Character.isWhitespace(resto.charAt(fin))) fin++;
        resto = resto.substring(0, fin);
        // Quitar signos de puntuación pegados al final
        while (resto.length() > 0 && ".,;:)]}>\"'".indexOf(resto.charAt(resto.length() - 1)) >= 0)
            resto = resto.substring(0, resto.length() - 1);
        while (resto.endsWith("/")) resto = resto.substring(0, resto.length() - 1);
        // Por seguridad, desde un enlace solo se aceptan repositorios de GitHub
        if (!resto.toLowerCase().startsWith("git=https://github.com/")) return null;
        return resto;
    }

    // Devuelve el pedido pendiente (y lo borra), o "" si no hay.
    public static String tomarEnlace(Context ctx)
    {
        SharedPreferences sp = ctx.getSharedPreferences(PREFS, Context.MODE_PRIVATE);
        String p = sp.getString(CLAVE, "");
        if (!p.isEmpty()) sp.edit().remove(CLAVE).commit();
        return p;
    }
}
