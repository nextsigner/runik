package org.unikode.runik;

import android.app.ActivityOptions;
import android.content.Context;
import android.content.Intent;
import android.content.res.Configuration;
import android.graphics.Insets;
import android.graphics.Point;
import android.graphics.Rect;
import android.hardware.display.DisplayManager;
import android.os.Build;
import android.os.Bundle;
import android.util.Log;
import android.view.Display;
import android.view.WindowInsets;
import android.view.WindowManager;
import android.view.WindowMetrics;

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

    // La pantalla donde está esta ventana:
    //   id \t ancho \t alto \t x \t y \t ancho útil \t alto útil \t 1 si es un escritorio, 0 si no
    // Lo útil es lo que queda sin la barra de tareas ni la de estado. Vacío si no se pudo saber.
    public static String actual(Context ctx)
    {
        try {
            WindowManager wm = (WindowManager) ctx.getSystemService(Context.WINDOW_SERVICE);
            Display d = Build.VERSION.SDK_INT >= 30 ? ctx.getDisplay() : wm.getDefaultDisplay();
            Point p = new Point();
            d.getRealSize(p);
            Rect r = new Rect(0, 0, p.x, p.y);
            if (Build.VERSION.SDK_INT >= 30) {
                WindowMetrics m = wm.getMaximumWindowMetrics();
                Insets i = m.getWindowInsets().getInsetsIgnoringVisibility(
                        WindowInsets.Type.systemBars() | WindowInsets.Type.displayCutout());
                r = new Rect(m.getBounds());
                r.left += i.left;
                r.top += i.top;
                r.right -= i.right;
                r.bottom -= i.bottom;
            }
            Configuration c = ctx.getResources().getConfiguration();
            boolean escritorio = d.getDisplayId() != Display.DEFAULT_DISPLAY       // una TV o un monitor
                    || (c.uiMode & Configuration.UI_MODE_TYPE_MASK) == Configuration.UI_MODE_TYPE_DESK
                    || c.toString().contains("mWindowingMode=freeform");           // ventana flotante
            return d.getDisplayId() + "\t" + p.x + "\t" + p.y + "\t" + r.left + "\t" + r.top + "\t"
                    + r.width() + "\t" + r.height() + "\t" + (escritorio ? 1 : 0);
        } catch (Throwable e) {
            Log.w("Runik", "RunikPantallas.actual: " + e);
            return "";
        }
    }

    // Como iniciar, con la ventana en ese lugar y de ese tamaño (en puntos de la pantalla).
    // Solo lo respetan los escritorios, donde las ventanas son libres.
    public static boolean iniciarEnArea(Context ctx, Intent intent, int pantalla, int x, int y, int ancho, int alto)
    {
        try {
            ActivityOptions o = ActivityOptions.makeBasic();
            if (pantalla >= 0)
                o.setLaunchDisplayId(pantalla);
            o.setLaunchBounds(new Rect(x, y, x + ancho, y + alto));
            Bundle b = o.toBundle();
            b.putInt("android.activity.windowingMode", 5);     // ventana libre (WINDOWING_MODE_FREEFORM)
            ctx.startActivity(intent, b);
            return true;
        } catch (Throwable e) {
            Log.w("Runik", "No se pudo abrir en ese lugar: " + e);
            return iniciar(ctx, intent, pantalla);
        }
    }
}
