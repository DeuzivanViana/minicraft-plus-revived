package com.minicraftplus.game;

import android.content.Context;
import android.content.pm.PackageManager;
import android.graphics.Insets;
import android.os.Build;
import android.os.Bundle;
import android.util.Log;
import android.view.DisplayCutout;
import android.view.View;
import android.view.WindowInsets;

import org.libsdl.app.SDLActivity;
import org.libsdl.app.SDLSurface;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;

/** Unpacks the files of the game and starts it. */
public class MinicraftActivity extends SDLActivity {
	private static final String TAG = "Minicraft";

	/** Exists when the files of the installed version are complete. */
	private static final String MARKER = "unpacked-";

	@Override
	protected String[] getLibraries() {
		return new String[] {"minicraft-plus"}; // Contains SDL
	}

	@Override
	protected void onCreate(Bundle savedInstanceState) {
		try {
			unpackData();
		} catch (IOException | PackageManager.NameNotFoundException e) {
			Log.e(TAG, "The files of the game could not be unpacked", e);
			finish();
		}
		super.onCreate(savedInstanceState);
	}

	/** The game reads normal files. They only have to be written after an installation or an update. */
	private void unpackData() throws IOException, PackageManager.NameNotFoundException {
		File folder = new File(getFilesDir(), "data");
		long version = getPackageManager().getPackageInfo(getPackageName(), 0).lastUpdateTime;
		File marker = new File(folder, MARKER + version);
		if (marker.exists()) return;

		delete(folder);
		String root = folder.getCanonicalPath() + File.separator;
		byte[] buffer = new byte[1 << 16];
		try (InputStream asset = getAssets().open("data.zip"); ZipInputStream zip = new ZipInputStream(asset)) {
			for (ZipEntry entry = zip.getNextEntry(); entry != null; entry = zip.getNextEntry()) {
				File file = new File(folder, entry.getName());
				if (!file.getCanonicalPath().startsWith(root)) throw new IOException("Wrong file: " + entry.getName());
				if (entry.isDirectory()) continue;
				File parent = file.getParentFile();
				if (!parent.isDirectory() && !parent.mkdirs()) throw new IOException("Could not create " + parent);
				try (OutputStream output = new FileOutputStream(file)) {
					for (int count = zip.read(buffer); count > 0; count = zip.read(buffer)) output.write(buffer, 0, count);
				}
			}
		}
		if (!marker.createNewFile()) throw new IOException("Could not create " + marker);
	}

	private static void delete(File file) {
		File[] children = file.listFiles();
		if (children != null) {
			for (File child : children) delete(child);
		}
		file.delete();
	}

	@Override
	protected SDLSurface createSDLSurface(Context context) {
		return new Surface(context);
	}

	/**
	 * Only keeps the buttons away from the camera. The original also keeps the areas of the system gestures free,
	 * which would make the game smaller, although these gestures need two swipes in a game.
	 */
	private static class Surface extends SDLSurface {
		Surface(Context context) {
			super(context);
		}

		@Override
		public WindowInsets onApplyWindowInsets(View view, WindowInsets insets) {
			if (Build.VERSION.SDK_INT >= 30) {
				Insets cutout = insets.getInsets(WindowInsets.Type.displayCutout());
				SDLActivity.onNativeInsetsChanged(cutout.left, cutout.right, cutout.top, cutout.bottom);
			} else if (Build.VERSION.SDK_INT >= 28) {
				DisplayCutout cutout = insets.getDisplayCutout();
				if (cutout != null) {
					SDLActivity.onNativeInsetsChanged(
						cutout.getSafeInsetLeft(), cutout.getSafeInsetRight(), cutout.getSafeInsetTop(), cutout.getSafeInsetBottom());
				}
			}
			return insets;
		}
	}
}
