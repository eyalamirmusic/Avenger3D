#include "Film/Timeline/Data/Groups.h"

namespace Avenger
{
void addGroup8(FilmBuilder& film)
{
    film.shot(116, 148.04, 149.44) // 148.04 to 149.44, scene cut
        .part(1)
        .panel({23, 4, 711, 606}, "vocalist/front-window", {.panX = -0.027f})
        .panel({754, 15, 485, 705},
               "drummer/kit-high-front-left",
               {.quarterTurns = 1, .panX = -0.091f})
        .panel({164, 490, 385, 217}, "jordan/ipad-closeup-handheld");

    film.shot(116, 149.44, 149.60) // 149.44 to 149.60, panel 3 is wiped away
        .part(2)
        .panel({23, 4, 711, 606}, "vocalist/front-window", {.panX = -0.027f})
        .panel({754, 15, 485, 705},
               "drummer/kit-high-front-left",
               {.quarterTurns = 1, .panX = -0.091f});

    film.shot(117, 149.60, 150.32) // 149.60 to 150.32, panel cut
        .panel({23, 4, 711, 606}, "vocalist/front-window", {.panX = -0.027f})
        .panel({799, 3, 480, 711}, "jordan/over-left-shoulder-low");

    film.shot(118, 150.32, 152.72) // 150.32 to 152.72, scene cut
        .panel({198, 10, 420, 251},
               "vocalist/front-window",
               {.zoom = 1.43f, .panX = 0.031f, .panY = -0.15f})
        .panel({799, 3, 480, 710}, "jordan/over-left-shoulder-low")
        .panel({9, 274, 779, 439}, "guitarist/duo-sofa-front");

    film.shot(119, 152.72, 153.60) // 152.72 to 153.60, scene cut
        .panel({198, 10, 420, 251},
               "vocalist/front-window",
               {.zoom = 1.43f, .panX = 0.031f, .panY = -0.15f})
        .panel({799, 3, 480, 710}, "jordan/over-left-shoulder-low")
        .panel({15, 274, 747, 434},
               "drummer/kit-high-front-left",
               {.panX = -0.015f});

    film.shot(120, 153.60, 153.64) // one frame: panel 2 comes late
        .part(1)
        .panel({7, 0, 446, 522}, "jordan/keys-high-side")
        .panel({899, 138, 370, 452}, "jordan/floor-ipad-lap")
        .panel({69, 529, 331, 186}, "vocalist/face-from-right-window");

    film.shot(120, 153.64, 156.12) // 153.64 to 156.12, panel cut
        .part(2)
        .panel({7, 0, 446, 522}, "jordan/keys-high-side")
        .panel({461, 5, 424, 708}, "bassist/on-piano-stool", {.quarterTurns = 1})
        .panel({899, 138, 370, 452}, "jordan/floor-ipad-lap")
        .panel({69, 529, 331, 186}, "vocalist/face-from-right-window");

    film.shot(121, 156.12, 159.08) // 156.12 to 159.08, scene cut
        .panel({6, 9, 885, 513},
               "drummer/kit-high-front-left",
               {.panX = -0.0148f})
        .panel({899, 138, 370, 452}, "jordan/floor-ipad-lap")
        .panel({69, 529, 331, 186}, "vocalist/face-from-right-window")
        .panel({414, 531, 324, 182}, "keys/arms-from-below");

    film.shot(122, 159.08, 159.24) // 159.08 to 159.24, panel cut
        .panel({6, 9, 885, 513},
               "drummer/kit-high-front-left",
               {.panX = -0.0148f})
        .panel({69, 529, 331, 186}, "vocalist/face-from-right-window")
        .panel({414, 531, 324, 182}, "keys/arms-from-below");

    film.shot(123, 159.24, 161.00) // 159.24 to 161.00, scene cut
        .panel({11, 8, 465, 704},
               "vocalist/low-front-navy-close",
               {.zoom = 1.08f, .panY = 0.036f})
        .panel({485, 8, 355, 707},
               "keys/sofa-front-standing",
               {.zoom = 1.1f, .panX = -0.029f, .panY = 0.0454f})
        .panel({846, 3, 429, 717}, "guitarist/standing-front-handheld");

    film.shot(124, 161.00, 162.40) // 161.00 to 162.40, scene cut
        .panel({11, 8, 465, 704},
               "vocalist/low-front-navy-close",
               {.zoom = 1.08f, .panY = 0.036f})
        .panel({491, 9, 778, 706}, "jordan/kneeling-profile");

    film.shot(125, 162.40, 164.08) // 162.40 to 164.08, scene cut
        .panel({489, 6, 786, 442}, "drummer/kit-high-front-left")
        .panel({11, 8, 465, 704},
               "vocalist/low-front-navy-close",
               {.zoom = 1.08f, .panY = 0.036f})
        .panel({629, 454, 487, 260},
               "bassist/seated-by-amp",
               {.quarterTurns = 1, .panX = -0.14f});

    film.shot(126, 164.08, 165.04) // 164.08 to 165.04, scene cut
        .panel({489, 6, 786, 442}, "drummer/kit-high-front-left")
        .panel({961, 460, 313, 255},
               "vocalist/front-window",
               {.mirror = true,
                .zoom = 1.86f,
                .panX = -0.035f,
                .panY = -0.075f});

    film.shot(127, 165.04, 167.40) // 165.04 to 167.40, scene cut
        .panel({486, 8, 784, 444},
               "keys/sofa-front-standing",
               {.zoom = 3.17f, .panY = 0.108f})
        .panel({6, 6, 475, 712},
               "guitarist/standing-front-handheld",
               {.quarterTurns = 3,
                .zoom = 2.15f,
                .panX = 0.081f,
                .panY = -0.026f})
        .panel({498, 456, 456, 260}, "vocalist/profile-left-ear-cup-navy")
        .panel({961, 460, 313, 255},
               "vocalist/front-window",
               {.mirror = true,
                .zoom = 1.86f,
                .panX = -0.035f,
                .panY = -0.075f});

    film.shot(128, 167.40, 168.40) // 167.40 to 168.40, scene cut
        .panel({16, 5, 470, 708},
               "vocalist/face-from-right-window",
               {.zoom = 1.03f, .panX = -0.234f, .panY = 0.003f})
        .panel({500, 6, 778, 710}, "vocalist/low-front-navy-wide");

    film.shot(129, 168.40, 169.80) // 168.40 to 169.80, scene cut
        .panel({428, 14, 501, 240},
               "guitarist/standing-front-handheld",
               {.zoom = 2.6f, .panX = 0.04f, .panY = 0.1f})
        .panel({16, 10, 406, 430},
               "vocalist/face-from-right-window",
               {.zoom = 1.77f, .panX = -0.175f, .panY = 0.056f})
        .panel({936, 27, 343, 633},
               "bassist/seated-by-amp",
               {.zoom = 1.02f, .panX = -0.14f})
        .panel({460, 262, 466, 451},
               "jordan/kneeling-profile",
               {.zoom = 1.94f, .panX = 0.041f, .panY = -0.242f})
        .panel({12, 450, 427, 262},
               "drummer/kit-high-front-left",
               {.zoom = 1.08f, .panX = -0.075f, .panY = 0.037f});

    film.shot(130, 169.80, 170.92) // 169.80 to 170.92, scene cut
        .fadeOut(1.0)
        .panel({0, 5, 477, 711},
               "keys/sofa-front-standing",
               {.zoom = 1.24f, .panX = 0.004f, .panY = -0.096f})
        .panel({490, 0, 786, 716},
               "vocalist/front-window",
               {.mirror = true, .zoom = 1.18f, .panX = -0.084f, .panY = 0.064f});

    film.shot(131, 170.92, 172.76) // 170.92 to 172.76, panel cut
        .panel({0, 0, 1280, 720}, "graphic/logo");

    film.shot(132, 172.76, 196.76) // 172.76 to 196.76, panel cut
        .panel({0, 0, 1280, 720}, "graphic/end-card")
        .panel({640, 366, 598, 337}, "jordan/over-left-shoulder-high");
}
} // namespace Avenger
