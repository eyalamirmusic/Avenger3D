#include "Film/Timeline/Data/Groups.h"

namespace Avenger
{
void addGroup2(FilmBuilder& film)
{
    film.shot(21, 28.64, 28.96) // 28.64 to 28.96, scene cut
        .panel({1, 0, 769, 720}, "keys/hands-high-front");

    film.shot(22, 28.96, 30.00) // 28.96 to 30.00, panel cut
        .panel({816, 5, 389, 390}, "drummer/hihat-foot-high")
        .panel({1, 0, 769, 720}, "keys/hands-high-front");

    film.shot(23, 30.00, 32.44) // 30.00 to 32.44, panel cut
        .panel({816, 5, 389, 390}, "drummer/hihat-foot-high")
        .panel({1, 0, 769, 720}, "keys/hands-high-front")
        .panel({787, 393, 490, 320},
               "ipad/touch-keys-hands",
               {.zoom = 1.09f, .panY = 0.029f});

    film.shot(24, 32.44, 34.40) // 32.44 to 34.40, scene cut
        .panel({0, 0, 1280, 720}, "drummer/cymbal-tap-blue-shirt");

    film.shot(25, 34.40, 36.04) // 34.40 to 36.04, scene cut
        .panel({5, 33, 679, 658},
               "keys/side-right-face-to-camera",
               {.panX = -0.04f})
        .panel({693, 0, 584, 715},
               "drummer/cymbal-tap-blue-shirt",
               {.zoom = 1.44f, .panX = -0.098f, .panY = 0.1527f});

    film.shot(26, 36.04, 36.60) // 36.04 to 36.60, scene cut
        .panel({0, 0, 1280, 720}, "bassist/pickups-ecu-piano");

    film.shot(27, 36.60, 37.44) // 36.60 to 37.44, scene cut
        .panel({0, 0, 419, 720},
               "drummer/snare-side-low-portrait",
               {.quarterTurns = 1,
                .zoom = 1.03f,
                .panX = 0.022f,
                .panY = -0.014f})
        .panel({455, 4, 825, 716}, "vocalist/profile-left-low");

    film.shot(28, 37.44, 38.24) // 37.44 to 38.24, panel cut
        .panel({0, 0, 398, 720},
               "ipad/touch-keys-hands",
               {.quarterTurns = 1,
                .zoom = 1.58f,
                .panX = -0.034f,
                .panY = -0.072f})
        .panel({455, 4, 825, 716}, "vocalist/profile-left-low");

    film.shot(29, 38.24, 38.68) // 38.24 to 38.68, panel cut
        .panel({0, 0, 446, 720}, "keys/high-front-left")
        .panel({455, 4, 825, 716}, "vocalist/profile-left-low");

    film.shot(30, 38.68, 39.56) // 38.68 to 39.56, panel cut
        .panel({0, 0, 446, 461},
               "keys/high-front-left",
               {.zoom = 1.56f, .panY = -0.1794f})
        .panel({455, 4, 825, 716}, "vocalist/profile-left-low")
        .panel({88, 463, 264, 251},
               "bassist/pickups-ecu-piano",
               {.zoom = 1.02f, .panX = -0.205f});

    film.shot(31, 39.56, 40.08) // 39.56 to 40.08, scene cut
        .panel({0, 0, 446, 461},
               "keys/high-front-left",
               {.zoom = 1.56f, .panY = -0.1794f})
        .panel({453, 9, 826, 701},
               "ipad/touch-keys-hands",
               {.quarterTurns = 3, .panX = -0.016f})
        .panel({88, 463, 264, 251},
               "bassist/pickups-ecu-piano",
               {.zoom = 1.02f, .panX = -0.205f});

    film.shot(32, 40.08, 40.92) // 40.08 to 40.92, scene cut
        .panel({0, 0, 1280, 720}, "vocalist/face-three-quarter-right-tablet");

    film.shot(33, 40.92, 42.12) // 40.92 to 42.12, scene cut
        .panel({8, 39, 727, 645},
               "vocalist/profile-right-tablet",
               {.panX = -0.1829f})
        .panel({741, 5, 534, 706},
               "drummer/snare-side-low-portrait",
               {.quarterTurns = 1,
                .zoom = 1.43f,
                .panX = -0.09f,
                .panY = 0.15f});

    film.shot(34, 42.12, 42.84) // 42.12 to 42.84, scene cut
        .panel({0, 0, 1280, 720}, "vocalist/face-three-quarter-right-tablet");

    film.shot(35, 42.84, 44.00) // 42.84 to 44.00, scene cut
        .panel({8, 39, 727, 645},
               "vocalist/profile-right-tablet",
               {.panX = -0.1829f})
        .panel({741, 10, 534, 705},
               "keys/side-right-face-to-camera",
               {.quarterTurns = 1,
                .zoom = 1.35f,
                .panX = 0.055f,
                .panY = 0.1296f});

    film.shot(36, 44.00, 44.56) // 44.00 to 44.56, scene cut
        .panel({7, 190, 699, 373},
               "drummer/snare-side-low-portrait",
               {.quarterTurns = 1,
                .zoom = 1.43f,
                .panX = -0.055f,
                .panY = 0.15f})
        .panel({715, 9, 556, 695},
               "vocalist/face-three-quarter-right-tablet",
               {.mirror = true, .zoom = 1.04f, .panX = 0.27f, .panY = -0.005f});
}
} // namespace Avenger
