package com.openbf1942.plus;

import android.util.Log;

import org.libsdl.app.SDLActivity;

import java.io.File;
import java.util.ArrayList;
import java.util.Scanner;

// Android entry point. SDLActivity runs libSDL2.so and then SDL_main in libmain.so (engine/mapview.cpp).
// Without arguments the engine opens the menu on the game folder in the app's external files folder. An optional
// args.txt there (or in the internal files folder) gives the usual arguments, e.g. "BF1942 bf1942 El_Alamein --play 1".
public class MainActivity extends SDLActivity {
    @Override
    protected String[] getLibraries() {
        return new String[]{"SDL2", "main"};
    }

    @Override
    protected String[] getArguments() {
        try {
            File ext = getContext().getExternalFilesDir(null);
            File file = ext != null ? new File(ext, "args.txt") : null;
            if (file == null || !file.isFile()) file = new File(getContext().getFilesDir(), "args.txt");
            if (file.isFile()) {
                ArrayList<String> args = new ArrayList<>();
                Scanner in = new Scanner(file, "UTF-8");
                in.useDelimiter("\\s+");
                while (in.hasNext()) {
                    String s = in.next();
                    if (!s.isEmpty()) args.add(s);
                }
                in.close();
                if (!args.isEmpty()) {
                    Log.v("OpenBF1942", "args.txt: " + args);
                    return args.toArray(new String[0]);
                }
            }
        } catch (Exception e) {
            Log.w("OpenBF1942", "args.txt: " + e);
        }
        return new String[0];
    }
}
