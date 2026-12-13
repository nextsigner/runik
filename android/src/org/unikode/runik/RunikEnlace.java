package org.unikode.runik;

import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.os.Bundle;

// Recibe los enlaces de Runik, por ejemplo:
//     runik://git=https://github.com/nextsigner/movete
//     https://github.com/nextsigner/movete?param=git     (o param=window)
//     file:///sdcard/Documents/runik/movete-main?param=folder (o param=window)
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

    // Busca en el enlace o en el texto compartido un pedido para Runik:
    //   runik://git=https://github.com/u/app        -> "git=https://github.com/u/app"
    //   https://github.com/u/app?param=git|window    -> la url tal cual
    //   file:///sdcard/.../app?param=folder|window   -> la url tal cual
    // (también con "runik://" adelante). Main.qml lo convierte con
    // convertirEnlace(). Devuelve null si no hay nada que sirva.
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
        for (String t : texto.split("\\s+")) {
            String r = pedido(t);
            if (r != null) return r;
        }
        return null;
    }

    static String pedido(String t)
    {
        // Quitar signos de puntuación pegados al final
        while (t.length() > 0 && ".,;:)]}>\"'".indexOf(t.charAt(t.length() - 1)) >= 0)
            t = t.substring(0, t.length() - 1);
        String l = t.toLowerCase();
        int i = l.indexOf("runik://");
        if (i >= 0) {
            t = t.substring(i + 8);
            l = t.toLowerCase();
        } else if (!l.startsWith("https://github.com/") && !l.startsWith("file://")) {
            return null;
        }
        if (l.startsWith("git=https://github.com/")) {
            while (t.endsWith("/")) t = t.substring(0, t.length() - 1);
            return t;
        }
        // Url con ?param=git, folder o window
        if ((l.startsWith("https://github.com/") || l.startsWith("file://"))
                && (l.contains("?param=") || l.contains("&param=")))
            return t;
        return null;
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
