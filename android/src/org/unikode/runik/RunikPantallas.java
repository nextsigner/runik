package org.unikode.runik;

import android.app.ActivityOptions;
import android.content.Context;
import android.content.Intent;
import android.graphics.Point;
import android.hardware.display.DisplayManager;
import android.os.Build;
import android.util.Log;
import android.view.Display;

// Pantallas del equipo (por ejemplo el celular y la TV con Smart Connect / Ready For)
// para elegir en cuál abrir otra ventana de Runik. Lo usa instancias.cpp.
public class RunikPantallas
{
    // Una línea por pantalla: id \t nombre \t ancho \t alto
    public static String listar(Context ctx)
    {
        StringBuilder sb = new StringBuilder();
        try {
            DisplayManager dm = (DisplayManager) ctx.getSystemService(Context.DISPLAY_SERVICE);
            for (Display d : dm.getDisplays()) {
                if (!d.isValid()) continue;
                // Las pantallas privadas (de otras apps) no sirven para abrir ventanas
                if ((d.getFlags() & Display.FLAG_PRIVATE) != 0) continue;
                Point p = new Point();
                d.getRealSize(p);
                String nombre = d.getName() == null ? "" : d.getName().replace('\t', ' ').replace('\n', ' ');
                sb.append(d.getDisplayId()).append('\t').append(nombre).append('\t')
                  .append(p.x).append('\t').append(p.y).append('\n');
            }
        } catch (Exception e) {
            Log.w("Runik", "RunikPantallas.listar: " + e);
        }
        return sb.toString();
    }

    // Abre la actividad en la pantalla pedida (-1 = donde decida Android).
    // Si esa pantalla no acepta ventanas, la abre en la normal y devuelve false.
    public static boolean iniciar(Context ctx, Intent intent, int pantalla)
    {
        if (pantalla >= 0 && Build.VERSION.SDK_INT >= 26) {
            try {
                ActivityOptions o = ActivityOptions.makeBasic();
                o.setLaunchDisplayId(pantalla);
                ctx.startActivity(intent, o.toBundle());
                return true;
            } catch (Exception e) {
                Log.w("Runik", "No se pudo abrir en la pantalla " + pantalla + ": " + e);
            }
        }
        ctx.startActivity(intent);
        return pantalla < 0;
    }
}
