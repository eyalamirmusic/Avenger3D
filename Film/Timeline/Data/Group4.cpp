#include "Film/Timeline/Data/Groups.h"

namespace Avenger
{
void addGroup4(FilmBuilder& film)
{
    film.shot(54, 69.56, 70.68) // 69.56 to 70.68, scene cut
        .panel({516, 24, 764, 555},
               "vocalist/face-three-quarter-left-spotlit",
               {.panX = 0.012f})
        .panel({8, 6, 507, 703},
               "drummer/snare-canted-from-right",
               {.quarterTurns = 1, .panX = 0.11f});

    film.shot(55, 70.68, 71.52) // 70.68 to 71.52, scene cut
        .panel({698, 7, 578, 426}, "vocalist/profile-left-canted-red")
        .panel({15, 239, 676, 475}, "vocalist/face-three-quarter-right-red")
        .panel({778, 441, 414, 274}, "guitarist/sunburst-front-by-door");

    film.shot(56, 71.52, 72.12) // 71.52 to 72.12, scene cut
        .panel({126, 5, 391, 219},
               "vocalist/face-three-quarter-left-spotlit",
               {.mirror = true})
        .panel({778, 441, 414, 274}, "guitarist/sunburst-front-by-door");

    film.shot(57, 72.12, 73.24) // 72.12 to 73.24, scene cut
        .panel({126, 5, 391, 219},
               "vocalist/face-three-quarter-left-spotlit",
               {.mirror = true})
        .panel({698, 7, 578, 426}, "vocalist/profile-left-canted-red")
        .panel({15, 239, 676, 475}, "vocalist/face-three-quarter-right-red")
        .panel({778, 441, 414, 274}, "guitarist/sunburst-front-by-door");

    film.shot(58, 73.24, 73.96) // 73.24 to 73.96, scene cut, panels.csv order 2, 1
        .panel({0, 0, 1280, 720}, "drummer/kit-high-side-left")
        .panel({0, 0, 280, 449},
               "vocalist/face-three-quarter-left-spotlit",
               {.zoom = 1.04f, .panX = -0.07f, .panY = 0.019f});

    film.shot(59, 73.96, 74.96) // 73.96 to 74.96, scene cut
        .panel({6, 3, 402, 714}, "guitarist/standing-front-right-full")
        .panel({874, 7, 397, 706}, "vocalist/face-low-tablet-warrior");

    film.shot(60, 74.96, 76.32) // 74.96 to 76.32, panel cut
        .panel({6, 3, 402, 714}, "guitarist/standing-front-right-full")
        .panel({420, 240, 447, 251}, "drummer/kit-high-side-left")
        .panel({874, 7, 397, 706}, "vocalist/face-low-tablet-warrior");

    film.shot(61, 76.32, 79.00) // 76.32 to 79.00, scene cut
        .panel({6, 6, 960, 538}, "bassist/seated-front")
        .panel({593, 331, 679, 382},
               "vocalist/canted-upturned-tablet-sky",
               {.mirror = true});

    film.shot(62, 79.00, 79.64) // 79.00 to 79.64, scene cut
        .panel({12, 2, 401, 713},
               "vocalist/face-low-tablet-warrior",
               {.mirror = true, .zoom = 1.01f, .panX = 0.001f, .panY = 0.003f})
        .panel({422, 118, 854, 480}, "drummer/kit-high-side-left");

    film.shot(63, 79.64, 82.08) // 79.64 to 82.08, scene cut
        .panel({419, 7, 846, 476}, "jordan/profile-monitor")
        .panel({7, 9, 397, 706}, "keys/treble-end-canted")
        .panel({726, 498, 221, 213},
               "vocalist/canted-upturned-tablet-sky",
               {.zoom = 1.94f, .panX = 0.224f, .panY = -0.03f});

    film.shot(64, 82.08, 83.20) // 82.08 to 83.20, scene cut
        .panel({563, 16, 707, 511},
               "vocalist/face-low-tablet-warrior",
               {.mirror = true, .zoom = 2.48f, .panY = -0.291f})
        .panel({7, 298, 533, 412},
               "guitarist/standing-front-right-full",
               {.zoom = 3.2f, .panX = 0.04f, .panY = -0.046f});

    film.shot(65, 83.20, 84.44) // 83.20 to 84.44, scene cut
        .panel({947, 7, 326, 439},
               "vocalist/canted-upturned-tablet-sky",
               {.quarterTurns = 3,
                .zoom = 4.02f,
                .panX = 0.074f,
                .panY = -0.035f})
        .panel({514, 160, 427, 414}, "jordan/profile-monitor", {.panX = 0.2099f})
        .panel({7, 308, 493, 405},
               "drummer/kit-high-side-left",
               {.zoom = 1.85f, .panX = -0.094f, .panY = 0.2297f});

    film.shot(66, 84.44, 85.48) // 84.44 to 85.48, scene cut
        .panel({0, 0, 1280, 720}, "keys/hands-top-down")
        .panel({572, 322, 240, 396},
               "vocalist/face-low-tablet-warrior",
               {.mirror = true, .zoom = 3.4f, .panX = 0.056f, .panY = -0.279f});

    film.shot(67, 85.48, 86.48) // 85.48 to 86.48, scene cut
        .panel({0, 0, 1280, 720}, "drummer/torso-over-hihat");

    film.shot(68, 86.48, 88.68) // 86.48 to 88.68, scene cut
        .panel({0, 0, 1280, 720}, "bassist/from-headstock");
}
} // namespace Avenger
