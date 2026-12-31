#include "Film/Timeline/Data/Groups.h"

namespace Avenger
{
void addGroup1(FilmBuilder& film)
{
    film.shot(1, 0.00, 5.80) // 0.00 to 5.80, film start
        .fadeIn(2.5)
        .panel({0, 0, 1280, 720},
               "ipad/start-screen",
               {.zoom = 1.11f, .panY = -0.008f});

    film.shot(2, 5.80, 11.28) // 5.80 to 11.28, scene cut
        .panel({13, 71, 649, 545}, "guitarist/seated-front-high")
        .panel({669, 112, 597, 460}, "ipad/start-screen", {.panX = 0.016f});

    film.shot(3, 11.28, 11.72) // 11.28 to 11.72, scene cut
        .panel({0, 0, 1280, 720}, "jordan/ipad-lap-high-front-roll36cw");

    film.shot(4, 11.72, 12.72) // 11.72 to 12.72, scene cut
        .panel({19, 16, 668, 376}, "drummer/kick-pedal-low-linkage")
        .panel({696, 8, 575, 706}, "guitarist/right-side-high-canted");

    film.shot(5, 12.72, 13.64) // 12.72 to 13.64, panel cut
        .panel({19, 16, 668, 376}, "drummer/kick-pedal-low-linkage")
        .panel({696, 8, 575, 706}, "guitarist/right-side-high-canted")
        .panel({199, 401, 283, 312},
               "jordan/ipad-lap-high-front-roll31ccw",
               {.panX = 0.0601f});

    film.shot(6, 13.64, 14.36) // 13.64 to 14.36, scene cut
        .panel({0, 0, 1280, 720}, "jordan/ipad-lap-high-front-roll31ccw");

    film.shot(7, 14.36, 15.60) // 14.36 to 15.60, scene cut
        .panel({9, 177, 771, 412},
               "guitarist/right-side-high-canted",
               {.zoom = 2.18f, .panY = 0.049f})
        .panel({792, 5, 477, 706}, "jordan/ipad-lap-high-front-level");

    film.shot(8, 15.60, 16.40) // 15.60 to 16.40, scene cut
        .panel({0, 0, 1280, 720},
               "drummer/kick-pedal-low-linkage",
               {.zoom = 1.02f, .panX = -0.0098f, .panY = 0.004f})
        // The inset lets the panel below show through.
        .panel({828, 370, 436, 343},
               "guitarist/right-side-high-canted",
               {.zoom = 2.87f,
                .panX = 0.083f,
                .panY = -0.035f,
                .opacity = 0.6f});

    film.shot(9, 16.40, 16.76) // 16.40 to 16.76, scene cut
        .panel({0, 0, 1280, 720}, "pedal/red-topdown-shoe");

    film.shot(10, 16.76, 17.44) // 16.76 to 17.44, scene cut
        .panel({0, 0, 1280, 720}, "drummer/kit-head-height-front-left");

    film.shot(11, 17.44, 19.72) // 17.44 to 19.72, scene cut
        .panel({9, 143, 695, 455}, "bassist/low-from-bridge")
        .panel({718, 2, 557, 713}, "keys/sofa-front-left-canted");

    film.shot(12, 19.72, 20.76) // 19.72 to 20.76, scene cut
        .panel({0, 4, 1280, 716}, "guitarist/seated-past-headstock");

    film.shot(13, 20.76, 22.40) // 20.76 to 22.40, scene cut
        .panel({314, 7, 624, 421},
               "jordan/profile-standing-wide",
               {.zoom = 1.34f, .panX = -0.018f, .panY = -0.046f})
        .panel({3, 437, 1253, 272},
               "guitarist/seated-past-headstock",
               {.zoom = 1.23f, .panX = -0.036f, .panY = 0.085f});

    film.shot(14, 22.40, 23.24) // 22.40 to 23.24, scene cut
        .panel({193, 0, 883, 709},
               "drummer/kit-head-height-front-left",
               {.zoom = 1.06f, .panY = -0.028f});

    film.shot(15, 23.24, 23.76) // 23.24 to 23.76, scene cut
        .panel({5, 342, 638, 372},
               "bassist/low-from-bridge",
               {.zoom = 1.69f, .panX = 0.145f, .panY = -0.045f});

    film.shot(16, 23.76, 24.44) // 23.76 to 24.44, panel cut
        .panel({940, 13, 329, 328},
               "keys/sofa-front-left-canted",
               {.quarterTurns = 3,
                .zoom = 1.37f,
                .panX = 0.014f,
                .panY = -0.133f})
        .panel({5, 342, 638, 372},
               "bassist/low-from-bridge",
               {.zoom = 1.69f, .panX = 0.145f, .panY = -0.045f});

    film.shot(17, 24.44, 25.40) // 24.44 to 25.40, panel cut
        .panel({940, 13, 329, 328},
               "keys/sofa-front-left-canted",
               {.quarterTurns = 3,
                .zoom = 1.37f,
                .panX = 0.014f,
                .panY = -0.133f})
        .panel({5, 342, 638, 372},
               "bassist/low-from-bridge",
               {.zoom = 1.69f, .panX = 0.145f, .panY = -0.045f})
        .panel({784, 347, 331, 368},
               "jordan/profile-standing-wide",
               {.zoom = 1.32f, .panX = 0.108f, .panY = -0.033f});

    film.shot(18, 25.40, 26.56) // 25.40 to 26.56, panel cut
        .panel({280, 2, 434, 333},
               "drummer/kit-head-height-front-left",
               {.zoom = 2.04f, .panX = 0.151f, .panY = 0.194f})
        .panel({940, 13, 329, 328},
               "keys/sofa-front-left-canted",
               {.quarterTurns = 3,
                .zoom = 1.37f,
                .panX = 0.014f,
                .panY = -0.133f})
        .panel({5, 342, 638, 372},
               "bassist/low-from-bridge",
               {.zoom = 1.69f, .panX = 0.145f, .panY = -0.045f})
        .panel({784, 347, 331, 368},
               "jordan/profile-standing-wide",
               {.zoom = 1.32f, .panX = 0.108f, .panY = -0.033f});

    film.shot(19, 26.56, 27.92) // 26.56 to 27.92, scene cut
        .panel({550, 7, 697, 368},
               "guitarist/seated-past-headstock",
               {.zoom = 1.29f, .panX = -0.022f, .panY = -0.13f})
        .panel({102, 0, 418, 720}, "keys/crossed-hands-front")
        .panel({635, 382, 584, 336},
               "drummer/kit-head-height-front-left",
               {.zoom = 2.04f, .panX = 0.161f, .panY = 0.196f});

    film.shot(20, 27.92, 28.64) // 27.92 to 28.64, scene cut
        .panel({0, 0, 1280, 720}, "jordan/profile-standing-wide");
}
} // namespace Avenger
