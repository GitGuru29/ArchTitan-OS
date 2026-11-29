import QtQuick
import Quickshell

import qs.modules.ii.mediaControls
import qs.modules.ii.overview

// ArchTitan minimal shell: only the two overlays the OS actually uses.
// No bar, clock, wallpaper layer, dock, sidebars, or search UI.
Scope {
    PanelLoader { component: MediaControls {} }
    PanelLoader { component: Overview {} }
}
