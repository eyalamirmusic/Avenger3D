#include "Film/Timeline/Data/Groups.h"

namespace Avenger
{
void addGroup5(FilmBuilder& film)
{
    film.shot(69, 88.68, 89.12) // 88.68 to 89.12, scene cut
        .panel({0, 0, 1280, 720}, "drummer/torso-over-hihat");

    film.shot(70, 89.12, 90.08) // 89.12 to 90.08, scene cut
        .panel({0, 0, 1280, 720},
               "guitarist/sunburst-torso-front",
               {.zoom = 1.24f, .panY = 0.077f});

    film.shot(71, 90.08, 91.40) // 90.08 to 91.40, scene cut
        .panel({580, 9, 691, 389}, "drummer/torso-over-hihat")
        .panel({7, 314, 562, 395}, "guitarist/sunburst-torso-front");

    film.shot(72, 91.40, 91.84) // 91.40 to 91.84, scene cut
        .panel({0, 0, 1280, 720}, "drummer/torso-over-hihat");

    film.shot(73, 91.84, 94.00) // 91.84 to 94.00, scene cut
        .panel({0, 0, 1280, 720}, "vocalist/front-slim-mic-left");

    film.shot(74, 94.00, 97.16) // 94.00 to 97.16, scene cut
        .panel({0, 0, 1280, 720}, "jordan/over-right-shoulder-synth");

    film.shot(75, 97.16, 99.40) // 97.16 to 99.40, scene cut
        .panel({316, 6, 670, 377}, "vocalist/front-slim-mic-right")
        .panel({9, 392, 571, 321}, "drummer/torso-over-hihat")
        .panel({769, 390, 504, 327},
               "bassist/from-headstock",
               {.zoom = 1.35f, .panX = 0.01f, .panY = 0.12f});

    film.shot(76, 99.40, 100.48) // 99.40 to 100.48, scene cut
        .panel({7, 10, 858, 482}, "jordan/over-left-shoulder-close")
        .panel({873, 8, 393, 699}, "guitarist/standing-front-full");

    film.shot(77, 100.48, 101.60) // 100.48 to 101.60, panel cut
        .panel({7, 10, 858, 482},
               "jordan/over-left-shoulder-close",
               {.zoom = 1.07f, .panX = -0.02f, .panY = 0.006f})
        .panel({873, 8, 393, 699}, "guitarist/standing-front-full")
        .panel({174, 496, 488, 219}, "pedal/red-from-player-barefoot");

    film.shot(78, 101.60, 102.16) // 101.60 to 102.16, scene cut
        .panel({0, 0, 1280, 720}, "guitarist/standing-past-headstock");

    film.shot(79, 102.16, 103.60) // 102.16 to 103.60, scene cut
        .panel({567, 3, 713, 710}, "keys/front-right-bent-over")
        .panel({6, 144, 558, 570}, "vocalist/front-banner-gaze-right");

    film.shot(80, 103.60, 103.84) // 103.60 to 103.84, scene cut
        .panel({853, 10, 419, 364}, "vocalist/face-ecu-three-quarter-left");

    film.shot(81, 103.84, 104.40) // 103.84 to 104.40, scene cut
        .panel({256, 7, 373, 361}, "bassist/profile-sofa")
        .panel({853, 10, 419, 364}, "vocalist/face-ecu-three-quarter-left")
        .panel({153, 375, 600, 337}, "vocalist/profile-right-banner")
        .panel({904, 381, 293, 331}, "vocalist/face-leaning-mic-left-red");

    film.shot(82, 104.40, 104.72) // 104.40 to 104.72, scene cut
        .panel({853, 10, 419, 364}, "vocalist/face-ecu-three-quarter-left")
        .panel({8, 242, 839, 472}, "drummer/kit-high-front");

    film.shot(83, 104.72, 105.36) // 104.72 to 105.36, scene cut
        .panel({274, 7, 321, 359}, "guitarist/leaning-profile-canted")
        .panel({853, 10, 419, 364}, "vocalist/face-ecu-three-quarter-left")
        .panel({153, 375, 600, 337}, "vocalist/profile-right-banner")
        .panel({904, 381, 293, 331}, "vocalist/face-leaning-mic-left-red");

    film.shot(84, 105.36, 105.84) // 105.36 to 105.84, scene cut
        .panel({853, 10, 419, 364}, "vocalist/face-ecu-three-quarter-left")
        .panel({6, 231, 839, 472}, "drummer/kit-high-front");

    film.shot(85, 105.84, 106.48) // 105.84 to 106.48, scene cut
        .panel({124, 2, 651, 367}, "keys/hands-synth-knobs-dark")
        .panel({853, 10, 419, 364}, "vocalist/face-ecu-three-quarter-left")
        .panel({153, 375, 600, 337}, "vocalist/profile-right-banner")
        .panel({904, 381, 293, 331}, "vocalist/face-leaning-mic-left-red");

    film.shot(86, 106.48, 107.72) // 106.48 to 107.72, scene cut, panels.csv order 2, 1
        .part(1)
        .panel({0, 0, 1280, 720}, "drummer/kit-high-front")
        .panel({180, 7, 257, 333},
               "vocalist/face-ecu-three-quarter-left",
               {.mirror = true,
                .zoom = 1.11f,
                .panX = -0.101f,
                .panY = -0.021f});

    film.shot(86, 107.72, 107.80) // 107.72 to 107.80, panel 1 is wiped away
        .part(2)
        .panel({0, 0, 1280, 720}, "drummer/kit-high-front");

    film.shot(86, 107.80, 107.84) // one frame: shot 087's panel 2 comes early
        .part(3)
        .panel({0, 0, 1280, 720}, "drummer/kit-high-front")
        .panel({671, 189, 607, 342}, "jordan/profile-high-close");
}
} // namespace Avenger
