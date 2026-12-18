package org.unikode.runik;

import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.content.pm.Signature;
import android.net.Uri;
import android.util.Log;

import androidx.core.content.FileProvider;

import java.io.File;
import java.util.Arrays;
import java.util.HashSet;

// Actualización de Runik: versión instalada e instalación del APK descargado.
// Lo usa actualizador.cpp. Ver ACTUALIZAR.md
public class InstaladorApk
{
    private static final String TAG = "RunikInstalador";

    // versionName del APK instalado, ej. "v1.12.18.0"
    public static String version(Context ctx)
    {
        try {
            String v = ctx.getPackageManager().getPackageInfo(ctx.getPackageName(), 0).versionName;
            return v == null ? "" : v;
        } catch (Throwable e) {
            Log.w(TAG, "version: " + e);
            return "";
        }
    }

    private static Signature[] firmas(PackageInfo p)
    {
        return p == null || p.signingInfo == null ? null : p.signingInfo.getApkContentsSigners();
    }

    // Abre el instalador de Android. Devuelve "" o el motivo por el que no se puede.
    public static String instalar(Context ctx, String ruta)
    {
        try {
            // Android no instala encima un APK firmado con otra clave y no explica por qué
            PackageManager pm = ctx.getPackageManager();
            Signature[] nueva = firmas(pm.getPackageArchiveInfo(ruta, PackageManager.GET_SIGNING_CERTIFICATES));
            Signature[] actual = firmas(pm.getPackageInfo(ctx.getPackageName(), PackageManager.GET_SIGNING_CERTIFICATES));
            if (nueva != null && actual != null
                    && !new HashSet<>(Arrays.asList(nueva)).equals(new HashSet<>(Arrays.asList(actual))))
                return "El APK nuevo está firmado con otra clave que el Runik instalado. "
                        + "Para usarlo hay que desinstalar Runik e instalarlo a mano.";

            Uri uri = FileProvider.getUriForFile(ctx, ctx.getPackageName() + ".qtprovider", new File(ruta));
            Intent it = new Intent(Intent.ACTION_VIEW);
            it.setDataAndType(uri, "application/vnd.android.package-archive");
            it.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_ACTIVITY_NEW_TASK);
            ctx.startActivity(it);
            return "";
        } catch (Throwable e) {
            Log.e(TAG, "instalar: " + e);
            return "No se pudo abrir el instalador de Android: " + e.getMessage();
        }
    }
}
