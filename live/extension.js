import Clutter from 'gi://Clutter';
import Meta from 'gi://Meta';
import St from 'gi://St';
import {Extension} from 'resource:///org/gnome/shell/extensions/extension.js';
import * as Main from 'resource:///org/gnome/shell/ui/main.js';

export default class ThetaMotion extends Extension {
    enable() {
        this._map = global.window_manager.connect_after('map', (_wm, actor) => {
            if (!St.Settings.get().enable_animations || Main.overview.visible ||
                actor.meta_window.get_window_type() !== Meta.WindowType.NORMAL ||
                actor.meta_window.is_fullscreen() || actor.translation_y !== 0)
                return;
            // Keep Shell's scale and opacity transitions intact.
            actor.translation_y = Math.min(42, actor.height * 0.09);
            actor.ease({
                translation_y: 0,
                duration: 350,
                mode: Clutter.AnimationMode.EASE_OUT_BACK,
            });
        });
    }

    disable() {
        global.window_manager.disconnect(this._map);
    }
}
