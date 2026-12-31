#include "Film/Timeline/Data/Groups.h"

namespace Avenger
{
void addGroup3(FilmBuilder& film)
{
    film.shot(37, 44.56, 45.36) // 44.56 to 45.36, scene cut
        .panel({929, 11, 242, 244},
               "vocalist/profile-left-low",
               {.zoom = 2.92f, .panX = -0.138f, .panY = -0.017f})
        .panel({7, 6, 818, 698}, "keys/front-high", {.panX = -0.075f});

    film.shot(38, 45.36, 47.96) // 45.36 to 47.96, panel cut
        .panel({929, 11, 242, 244},
               "vocalist/profile-left-low",
               {.zoom = 2.92f, .panX = -0.138f, .panY = -0.017f})
        .panel({7, 6, 818, 698}, "keys/front-high", {.panX = -0.075f})
        .panel({840, 263, 430, 452},
               "bassist/pickups-ecu-piano",
               {.quarterTurns = 3, .zoom = 1.03f, .panX = -0.21f});

    film.shot(39, 47.96, 49.00) // 47.96 to 49.00, scene cut
        .panel({7, 9, 1266, 274},
               "keys/front-high",
               {.zoom = 1.24f, .panY = 0.334f})
        .panel({5, 292, 1270, 415},
               "vocalist/face-three-quarter-right-tablet",
               {.panY = -0.178f});

    film.shot(40, 49.00, 49.84) // 49.00 to 49.84, scene cut
        .panel({0, 0, 1280, 720}, "vocalist/profile-right-tablet");

    film.shot(41, 49.84, 51.04) // 49.84 to 51.04, scene cut
        .panel({4, 1, 858, 714},
               "vocalist/face-three-quarter-right-tablet",
               {.panX = 0.162f})
        .panel({873, 6, 396, 704},
               "drummer/snare-side-low-portrait",
               {.quarterTurns = 1});

    film.shot(42, 51.04, 52.52) // 51.04 to 52.52, panel cut
        .panel({4, 1, 858, 714},
               "vocalist/face-three-quarter-right-tablet",
               {.panX = 0.162f})
        .panel({876, 8, 397, 704}, "pedal/blue-topdown-shoe");

    film.shot(43, 52.52, 53.80) // 52.52 to 53.80, scene cut, panels.csv order 2, 1
        .part(1)
        .panel({0, 0, 1280, 720},
               "guitarist/seated-overhead",
               {.zoom = 1.07f, .panY = -0.0327f})
        .panel({939, 17, 326, 269},
               "vocalist/face-three-quarter-right-tablet",
               {.zoom = 1.84f, .panX = 0.306f, .panY = -0.067f});

    film.shot(43, 53.80, 53.84) // 53.80 to 53.84, panel 1 is wiped away
        .part(2)
        .panel({0, 0, 1280, 720},
               "guitarist/seated-overhead",
               {.zoom = 1.07f, .panY = -0.0327f});

    film.shot(44, 53.84, 54.88) // 53.84 to 54.88, scene cut
        .panel({0, 0, 1280, 720}, "drummer/snare-overhead-front");

    film.shot(45, 54.88, 55.92) // 54.88 to 55.92, scene cut
        .panel({0, 0, 1280, 720}, "bassist/overhead");

    film.shot(46, 55.92, 58.16) // 55.92 to 58.16, scene cut
        .panel({11, 12, 441, 704},
               "guitarist/seated-overhead",
               {.quarterTurns = 1,
                .zoom = 1.02f,
                .panX = 0.039f,
                .panY = 0.008f})
        .panel({464, 11, 395, 702}, "bassist/overhead", {.quarterTurns = 1})
        .panel({873, 8, 396, 704},
               "drummer/snare-overhead-front",
               {.quarterTurns = 1});

    film.shot(47, 58.16, 59.00) // 58.16 to 59.00, scene cut
        .panel({10, 5, 318, 183}, "vocalist/profile-right-chin-up-red")
        .panel({344, 5, 931, 706}, "jordan/profile-shelves")
        .panel({9, 198, 320, 512},
               "vocalist/face-three-quarter-right-red",
               {.zoom = 1.21f, .panX = -0.082f, .panY = -0.083f});

    film.shot(48, 59.00, 61.52) // 59.00 to 61.52, panel cut
        .panel({7, 5, 324, 183}, "drummer/snare-canted-from-right")
        .panel({344, 5, 931, 706}, "jordan/profile-shelves")
        .panel({9, 198, 320, 512},
               "vocalist/face-three-quarter-right-red",
               {.zoom = 1.21f, .panX = -0.082f, .panY = -0.083f});

    film.shot(49, 61.52, 62.36) // 61.52 to 62.36, scene cut
        .panel({733, 3, 542, 710},
               "vocalist/face-three-quarter-left-spotlit",
               {.panX = -0.109f});

    film.shot(50, 62.36, 63.72) // 62.36 to 63.72, panel cut
        .panel({14, 105, 710, 532}, "guitarist/low-front-canted")
        .panel({733, 3, 542, 710},
               "vocalist/face-three-quarter-left-spotlit",
               {.panX = -0.109f});

    film.shot(51, 63.72, 65.40) // 63.72 to 65.40, panel cut
        .panel({9, 81, 714, 542}, "jordan/profile-shelves")
        .panel({733, 3, 542, 710},
               "vocalist/face-three-quarter-left-spotlit",
               {.panX = -0.109f});

    film.shot(52, 65.40, 66.00) // 65.40 to 66.00, scene cut
        .panel({105, 4, 510, 707},
               "drummer/snare-canted-from-right",
               {.quarterTurns = 1, .panX = 0.11f})
        .panel({733, 3, 542, 710},
               "vocalist/face-three-quarter-left-spotlit",
               {.panX = -0.109f});

    film.shot(53, 66.00, 69.56) // 66.00 to 69.56, scene cut
        .panel({422, 3, 609, 365}, "guitarist/sunburst-body-close")
        .panel({1043, 8, 232, 360},
               "ipad/touch-keys-hands",
               {.quarterTurns = 3,
                .zoom = 1.29f,
                .panX = -0.06f,
                .panY = -0.023f})
        .panel({8, 3, 399, 708},
               "bassist/standing-sunglasses",
               {.quarterTurns = 1})
        .panel({417, 373, 211, 341}, "vocalist/face-ecu-bleached")
        .panel({635, 378, 246, 340},
               "drummer/snare-canted-from-right",
               {.quarterTurns = 1, .panX = 0.11f})
        .panel({891, 377, 211, 339},
               "jordan/profile-shelves",
               {.zoom = 1.07f, .panX = -0.053f, .panY = -0.03f})
        .panel({1115, 376, 153, 333}, "keys/hands-bass-end-high");
}
} // namespace Avenger
