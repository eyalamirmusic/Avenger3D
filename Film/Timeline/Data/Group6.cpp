#include "Film/Timeline/Data/Groups.h"

namespace Avenger
{
void addGroup6(FilmBuilder& film)
{
    film.shot(87, 107.84, 110.16) // 107.84 to 110.16, scene cut
        .panel({8, 7, 656, 711}, "vocalist/bust-from-right-canted")
        .panel({671, 189, 607, 342}, "jordan/profile-high-close");

    film.shot(88, 110.16, 112.48) // 110.16 to 112.48, panel cut
        .panel({671, 2, 607, 342}, "bassist/seated-by-amp")
        .panel({8, 7, 656, 711}, "vocalist/bust-from-right-canted")
        .panel({869, 348, 208, 369}, "guitarist/standing-from-guitar-tail");

    film.shot(89, 112.48, 113.40) // 112.48 to 113.40, scene cut
        .panel({128, 72, 1024, 576}, "drummer/snare-toms-over-right-shoulder");

    film.shot(90, 113.40, 115.60) // 113.40 to 115.60, scene cut
        .panel({3, 89, 706, 567}, "keys/back-right-high")
        .panel({718, 8, 559, 707}, "vocalist/face-from-left-foam");

    film.shot(91, 115.60, 117.00) // 115.60 to 117.00, scene cut
        .panel({5, 9, 665, 706}, "vocalist/face-from-right-cupboard-banner")
        .panel({681, 8, 593, 706},
               "vocalist/low-front-navy-close",
               {.zoom = 1.38f, .panY = -0.136f});

    film.shot(92, 117.00, 118.40) // 117.00 to 118.40, scene cut
        .panel({61, 4, 531, 338},
               "vocalist/bust-from-right-canted",
               {.zoom = 2.68f, .panX = 0.094f, .panY = -0.309f})
        .panel({665, 13, 608, 341}, "jordan/profile-high-close")
        .panel({7, 354, 622, 350}, "keys/treble-end-face-by-keys")
        .panel({799, 362, 326, 353},
               "bassist/seated-by-amp",
               {.zoom = 1.02f, .panX = -0.24f});

    film.shot(93, 118.40, 119.12) // 118.40 to 119.12, panel cut, panels.csv order 1, 2, 4, 5, 3
        .panel({61, 4, 531, 338},
               "vocalist/bust-from-right-canted",
               {.zoom = 2.68f, .panX = 0.094f, .panY = -0.309f})
        .panel({665, 13, 608, 343}, "jordan/profile-high-close")
        .panel({7, 354, 625, 350}, "keys/treble-end-face-by-keys")
        .panel({798, 362, 327, 353},
               "bassist/seated-by-amp",
               {.zoom = 1.02f, .panX = -0.24f})
        .panel({444, 135, 419, 445},
               "drummer/snare-toms-over-right-shoulder",
               {.zoom = 1.29f, .panX = -0.176f, .panY = -0.065f});

    film.shot(94, 119.12, 123.60) // 119.12 to 123.60, scene cut
        .panel({11, 7, 847, 477}, "guitarist/seated-body-front")
        .panel({872, 6, 398, 708}, "vocalist/front-music-stand");

    film.shot(95, 123.60, 127.64) // 123.60 to 127.64, scene cut
        .panel({8, 7, 1268, 311},
               "vocalist/front-music-stand",
               {.zoom = 3.16f, .panX = -0.005f, .panY = -0.339f})
        .panel({9, 324, 1266, 393}, "guitarist/fretboard-close-neck-side");

    film.shot(96, 127.64, 128.20) // 127.64 to 128.20, panel cut
        .panel({8, 7, 1268, 311},
               "vocalist/front-music-stand",
               {.zoom = 3.16f, .panX = -0.005f, .panY = -0.339f})
        .panel({9, 324, 658, 393},
               "guitarist/fretboard-close-neck-side",
               {.zoom = 1.81f, .panX = -0.2398f})
        .panel({673, 320, 603, 398}, "drummer/snare-edge-low-left");

    film.shot(97, 128.20, 128.80) // 128.20 to 128.80, scene cut
        .panel({11, 5, 424, 459}, "bassist/standing-walk")
        .panel({440, 6, 400, 711}, "guitarist/seated-high-front")
        .panel({847, 6, 415, 707}, "vocalist/front-stare-foam-left");

    film.shot(98, 128.80, 129.80) // 128.80 to 129.80, panel cut
        .panel({11, 5, 424, 459}, "bassist/standing-walk")
        .panel({440, 6, 400, 711}, "guitarist/seated-high-front")
        .panel({847, 6, 415, 707}, "vocalist/front-stare-foam-left")
        .panel({9, 471, 418, 236}, "vocalist/mouth-ecu-from-right-red");

    film.shot(99, 129.80, 131.12) // 129.80 to 131.12, panel cut
        .panel({11, 5, 424, 459}, "bassist/standing-walk")
        .panel({440, 6, 400, 711}, "guitarist/seated-high-front")
        .panel({847, 6, 415, 707}, "vocalist/front-stare-foam-left")
        .panel({14, 471, 418, 245}, "drummer/kick-pedal-under-snare");
}
} // namespace Avenger
