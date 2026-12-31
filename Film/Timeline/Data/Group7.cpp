#include "Film/Timeline/Data/Groups.h"

namespace Avenger
{
void addGroup7(FilmBuilder& film)
{
    film.shot(100, 131.12, 131.80) // 131.12 to 131.80, panel cut
        .panel({11, 5, 424, 459}, "bassist/standing-walk")
        .panel({440, 6, 400, 711}, "guitarist/seated-high-front")
        .panel({849, 0, 427, 717}, "vocalist/mouth-ecu-front-red")
        .panel({14, 471, 418, 245}, "drummer/kick-pedal-under-snare");

    film.shot(101, 131.80, 132.12) // 131.80 to 132.12, scene cut
        .panel({5, 128, 848, 588},
               "guitarist/seated-high-front",
               {.zoom = 2.57f, .panY = 0.184f});

    film.shot(102, 132.12, 132.40) // 132.12 to 132.40, panel cut
        .panel({859, 5, 413, 328}, "drummer/snare-overhead-side-left")
        .panel({5, 128, 848, 588},
               "guitarist/seated-high-front",
               {.zoom = 2.57f, .panY = 0.184f});

    film.shot(103, 132.40, 133.04) // 132.40 to 133.04, scene cut
        .panel({571, 9, 280, 335}, "bassist/plucking-ecu")
        .panel({859, 5, 413, 328}, "drummer/snare-overhead-side-left")
        .panel({6, 124, 556, 454},
               "vocalist/front-music-stand",
               {.zoom = 4.4f, .panX = 0.015f, .panY = -0.383f})
        .panel({651, 358, 615, 346}, "guitarist/bowed-high-front-cold");

    film.shot(104, 133.04, 133.92) // 133.04 to 133.92, panel cut
        .panel({571, 9, 280, 335}, "bassist/plucking-ecu")
        .panel({859, 5, 413, 328}, "drummer/snare-overhead-side-left")
        .panel({5, 2, 563, 712}, "vocalist/front-over-mic-red")
        .panel({651, 358, 615, 346}, "guitarist/bowed-high-front-cold");

    film.shot(105, 133.92, 134.32) // 133.92 to 134.32, scene cut
        .panel({9, 5, 541, 339}, "guitarist/sunburst-body-sofa-blue-top")
        .panel({571, 9, 280, 335}, "bassist/plucking-ecu")
        .panel({859, 5, 413, 328}, "drummer/snare-overhead-side-left")
        .panel({7, 361, 616, 344}, "vocalist/front-mic-right-red")
        .panel({651, 358, 615, 346}, "guitarist/bowed-high-front-cold");

    film.shot(106, 134.32, 134.84) // 134.32 to 134.84, panel cut
        .part(1)
        .panel({7, 5, 554, 342}, "vocalist/canted-close-red")
        .panel({571, 9, 280, 335}, "bassist/plucking-ecu")
        .panel({859, 5, 413, 328}, "drummer/snare-overhead-side-left")
        .panel({18, 358, 621, 349}, "drummer/toms-low-front-left")
        .panel({651, 358, 615, 346}, "guitarist/bowed-high-front-cold");

    film.shot(106, 134.84, 136.04) // 134.84 to 136.04, hidden cut in one panel
        .part(2)
        .panel({7, 5, 554, 342}, "vocalist/canted-close-red")
        .panel({576, 5, 268, 342}, "vocalist/canted-narrow-red")
        .panel({859, 5, 413, 328}, "drummer/snare-overhead-side-left")
        .panel({18, 358, 621, 349}, "drummer/toms-low-front-left")
        .panel({651, 358, 615, 346}, "guitarist/bowed-high-front-cold");

    film.shot(107, 136.04, 136.56) // 136.04 to 136.56, panel cut
        .panel({4, 6, 566, 344}, "jordan/ipad-lap-side-pushin")
        .panel({576, 5, 268, 342}, "vocalist/canted-narrow-red")
        .panel({859, 5, 413, 328}, "drummer/snare-overhead-side-left")
        .panel({18, 358, 621, 349}, "drummer/toms-low-front-left")
        .panel({651, 358, 615, 346}, "guitarist/bowed-high-front-cold");

    film.shot(108, 136.56, 137.60) // 136.56 to 137.60, scene cut
        .panel({4, 4, 443, 710}, "vocalist/full-body-high")
        .panel({457, 7, 816, 706}, "jordan/ipad-lap-side-pushin");

    film.shot(109, 137.60, 139.08) // 137.60 to 139.08, panel cut
        .panel({5, 6, 445, 704}, "keys/front-right-canted")
        .panel({457, 7, 816, 706}, "jordan/ipad-lap-side-pushin");

    film.shot(110, 139.08, 140.12) // 139.08 to 140.12, panel cut
        .panel({13, 5, 425, 711}, "bassist/on-piano-stool", {.quarterTurns = 1})
        .panel({457, 7, 816, 706}, "jordan/ipad-lap-side-pushin");

    film.shot(111, 140.12, 141.80) // 140.12 to 141.80, scene cut
        .panel({0, 0, 1280, 720}, "jordan/ipad-closeup-handheld");

    film.shot(112, 141.80, 142.48) // 141.80 to 142.48, scene cut
        .panel({7, 119, 862, 485}, "drummer/kit-high-front-left")
        .panel({875, 4, 399, 709},
               "jordan/ipad-closeup-handheld",
               {.quarterTurns = 3});

    film.shot(113, 142.48, 144.56) // 142.48 to 144.56, scene cut
        .panel({8, 3, 399, 709},
               "jordan/ipad-closeup-handheld",
               {.quarterTurns = 1})
        .panel({417, 10, 286, 701}, "vocalist/profile-left-scream")
        .panel({712, 10, 555, 699},
               "guitarist/duo-sofa-front",
               {.zoom = 1.06f, .panX = -0.286f, .panY = 0.0283f});

    film.shot(114, 144.56, 145.48) // 144.56 to 145.48, scene cut
        .panel({0, 0, 1280, 720}, "jordan/ipad-closeup-handheld");

    film.shot(115, 145.48, 147.40) // 145.48 to 147.40, scene cut
        .part(1)
        .panel({6, 8, 358, 134}, "guitarist/fretboard-front-level")
        .panel({364, 0, 476, 274}, "jordan/ipad-closeup-handheld")
        .panel({846, 3, 424, 713}, "bassist/on-piano-stool", {.quarterTurns = 1})
        .panel({6, 152, 351, 555}, "keys/front-right-canted")
        .panel({372, 294, 436, 416},
               "drummer/kit-high-front-left",
               {.panX = -0.205f});

    film.shot(115, 147.40, 148.04) // 147.40 to 148.04, hidden cut in one panel
        .part(2)
        .panel({52, 2, 256, 144}, "guitarist/sofa-recline-high")
        .panel({364, 0, 476, 274}, "jordan/ipad-closeup-handheld")
        .panel({846, 3, 424, 713}, "bassist/on-piano-stool", {.quarterTurns = 1})
        .panel({6, 152, 351, 555}, "keys/front-right-canted")
        .panel({372, 294, 436, 416},
               "drummer/kit-high-front-left",
               {.panX = -0.205f});
}
} // namespace Avenger
