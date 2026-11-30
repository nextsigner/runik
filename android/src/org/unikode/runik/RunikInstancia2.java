package org.unikode.runik;

import android.content.Intent;

import org.qtproject.qt.android.bindings.QtActivity;

// Ranura 2 de Runik: una copia completa de Runik que corre en su propio
// proceso (":inst2", ver AndroidManifest.xml), con su propio motor QML.
// Se abre desde QML con instancias.abrir(...): ver INSTANCIAS.md
public class RunikInstancia2 extends QtActivity
{
    @Override
    public void onNewIntent(Intent intent)
    {
        super.onNewIntent(intent);
        // Así getIntent() devuelve el pedido nuevo (runik_param)
        setIntent(intent);
    }
}
