// SPDX-License-Identifier: GPL-2.0-or-later
package org.neo98.android;

import android.app.Activity;
import android.content.Intent;
import android.os.Bundle;
import android.os.IBinder;
import android.os.RemoteException;

// The session lock has been released, but USER, FEX and the system store
// have process lifetimes. Start the new guest once the old process is gone.
public final class RestartActivity extends Activity {
    private IBinder previous;
    private final IBinder.DeathRecipient stopped = () -> runOnUiThread(this::launch);

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        previous = getIntent().getExtras().getBinder("lifetime");
        try {
            previous.linkToDeath(stopped, 0);
        } catch (RemoteException alreadyStopped) {
            launch();
        }
    }

    private void launch() {
        if (isFinishing() || isDestroyed()) return;
        startActivity(new Intent(this, MachineActivity.class)
                .putExtra("boot", getIntent().getIntExtra("boot", 1))
                .putExtra("restore", getIntent().getStringExtra("restore")));
        finish();
    }

    @Override protected void onDestroy() {
        if (previous != null && previous.isBinderAlive()) previous.unlinkToDeath(stopped, 0);
        super.onDestroy();
    }
}
