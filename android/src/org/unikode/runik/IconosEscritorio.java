package org.unikode.runik;

import android.content.Context;
import android.content.Intent;
import android.content.pm.ShortcutInfo;
import android.content.pm.ShortcutManager;
import android.util.Log;

// Consulta los íconos de Runik que ya están en la pantalla de inicio.
// Se usa desde QML con unik.runikDesktopShortcutExists("movete")
public class IconosEscritorio
{
    // true si hay un ícono con ese texto en su id o en su pedido (runik_param),
    // sin distinguir mayúsculas. Sirve para los creados por la app ("git=...movete")
    // y para los creados con el botón Crear Icono ("folder=.../Movete-main").
    public static boolean existe(Context ctx, String texto)
    {
        if (ctx == null || texto == null || texto.isEmpty()) return false;
        String t = texto.toLowerCase();
        try {
            ShortcutManager sm = (ShortcutManager) ctx.getSystemService(Context.SHORTCUT_SERVICE);
            if (sm == null) return false;
            for (ShortcutInfo s : sm.getPinnedShortcuts()) {
                if (s.getId().toLowerCase().contains(t)) return true;
                Intent it = s.getIntent();
                String p = it != null ? it.getStringExtra("runik_param") : null;
                if (p != null && p.toLowerCase().contains(t)) return true;
            }
        } catch (Throwable e) {
            Log.w("RunikIconos", "existe: " + e);
        }
        return false;
    }
}
