package org.unikode.runik;

import android.app.Activity;
import android.content.Context;
import android.graphics.Color;
import android.os.Bundle;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.view.accessibility.AccessibilityNodeInfo;

// Capa de exploración para TalkBack.
//
// Con TalkBack prendido, Android no le pasa el dedo a la app: lo convierte en
// eventos "hover" que Qt usa solo para buscar elementos en su árbol de
// accesibilidad, y QML nunca se entera de dónde está el dedo.
//
// Esta vista transparente se pone ENCIMA de la app QML (solo con TalkBack
// prendido y solo si la app lo pide con accesibilidad.exploracionPropia = true):
//   - Recibe los "hover" de TalkBack y le pasa a QML la posición del dedo
//     (accesibilidad.explorado(x, y, fase)): la app dice qué hay debajo.
//   - Es un único elemento enfocable para TalkBack, así que el doble toque ya
//     no rebota: llega como accesibilidad.dobleToque().
//   - Deslizar arriba / abajo con un dedo (si TalkBack lo permite): accesibilidad.ajustado(+1 / -1).
//   - Los toques reales (por ejemplo, arrastrar con dos dedos) NO los toma:
//     siguen llegando a la app como siempre.
//
// Se controla desde C++ (accesibilidad.cpp) con poner(contexto, visible).
public class CapaExploracion extends View
{
    private static CapaExploracion s_capa = null;

    // Implementadas en accesibilidad.cpp (registerNativeMethods)
    static native void explorado(float x, float y, int fase);
    static native void dobleToque();
    static native void ajustado(int direccion);

    public CapaExploracion(Context contexto)
    {
        super(contexto);
        setBackgroundColor(Color.TRANSPARENT);
        setFocusable(true);
        setClickable(true);   // así TalkBack la enfoca al pasar el dedo
        setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_YES);
        setContentDescription("Exploración");
    }

    // Muestra u oculta la capa. Se puede llamar desde cualquier hilo.
    public static void poner(final Context contexto, final boolean visible)
    {
        if (!(contexto instanceof Activity))
            return;
        final Activity actividad = (Activity) contexto;
        actividad.runOnUiThread(new Runnable() {
            @Override
            public void run()
            {
                if (visible && s_capa == null) {
                    s_capa = new CapaExploracion(actividad);
                    actividad.addContentView(s_capa, new ViewGroup.LayoutParams(
                            ViewGroup.LayoutParams.MATCH_PARENT,
                            ViewGroup.LayoutParams.MATCH_PARENT));
                }
                if (s_capa != null) {
                    s_capa.setVisibility(visible ? View.VISIBLE : View.GONE);
                    if (visible)
                        s_capa.bringToFront();
                }
            }
        });
    }

    // Dedo de TalkBack (exploración táctil): se le pasa la posición a QML
    // en píxeles de pantalla. fase: 0 = apoyó, 1 = se movió, 2 = levantó.
    @Override
    public boolean dispatchHoverEvent(MotionEvent evento)
    {
        int fase = -1;
        switch (evento.getActionMasked()) {
        case MotionEvent.ACTION_HOVER_ENTER: fase = 0; break;
        case MotionEvent.ACTION_HOVER_MOVE:  fase = 1; break;
        case MotionEvent.ACTION_HOVER_EXIT:  fase = 2; break;
        }
        if (fase >= 0)
            explorado(evento.getRawX(), evento.getRawY(), fase);
        // super: le avisa a TalkBack que el dedo está sobre esta vista (la enfoca)
        return super.dispatchHoverEvent(evento);
    }

    // Toques reales (dos dedos, etc.): no se toman, pasan a la app de abajo.
    @Override
    public boolean dispatchTouchEvent(MotionEvent evento)
    {
        return false;
    }

    @Override
    public void onInitializeAccessibilityNodeInfo(AccessibilityNodeInfo info)
    {
        super.onInitializeAccessibilityNodeInfo(info);
        // Como control deslizante, para que TalkBack mande "subir" y "bajar"
        info.setClassName("android.widget.SeekBar");
        info.addAction(AccessibilityNodeInfo.AccessibilityAction.ACTION_CLICK);
        info.addAction(AccessibilityNodeInfo.AccessibilityAction.ACTION_SCROLL_FORWARD);
        info.addAction(AccessibilityNodeInfo.AccessibilityAction.ACTION_SCROLL_BACKWARD);
    }

    @Override
    public boolean performAccessibilityAction(int accion, Bundle argumentos)
    {
        if (accion == AccessibilityNodeInfo.ACTION_CLICK) {
            dobleToque();
            return true;
        }
        if (accion == AccessibilityNodeInfo.ACTION_SCROLL_FORWARD) {
            ajustado(1);
            return true;
        }
        if (accion == AccessibilityNodeInfo.ACTION_SCROLL_BACKWARD) {
            ajustado(-1);
            return true;
        }
        return super.performAccessibilityAction(accion, argumentos);
    }
}
