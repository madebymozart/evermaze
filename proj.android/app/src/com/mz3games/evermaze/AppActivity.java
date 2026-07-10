/****************************************************************************
 Copyright (c) 2019-present Axmol Engine contributors.
 Copyright (c) 2026 MZ3 Games.
****************************************************************************/
package com.mz3games.evermaze;

import android.os.Build;
import android.os.Bundle;
import android.view.WindowManager;

import dev.axmol.lib.AxmolActivity;
import dev.axmol.lib.SharedLoader;

public final class AppActivity extends AxmolActivity {
    static {
        SharedLoader.load();
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.setEnableVirtualButton(false);
        super.onCreate(savedInstanceState);
        if (!isTaskRoot()) {
            return;
        }

        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.P) {
            WindowManager.LayoutParams params = getWindow().getAttributes();
            params.layoutInDisplayCutoutMode =
                    WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
            getWindow().setAttributes(params);
        }
    }
}
