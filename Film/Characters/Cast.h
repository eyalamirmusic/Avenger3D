#pragma once

#include "Film/Characters/Figure.h"

#include <string_view>

// The seven people of the film as whole figures, each with everything they wear
// in it. See docs/claude/characters.md.
//
//   singer = addFigure(builder, castFigure(CastMember::Vocalist));
//   ...
//   dress(pose, CastMember::Vocalist, "red");
//   applyFigurePose(stage, singer, pose);
//
// Outfits, the first being what an undressed pose shows, and accessories, the
// first in brackets being what each outfit goes with:
//
//   Jordan     brown-print                       [headphones] none headphones-glasses
//   Vocalist   green-check red navy              [headphones] none round-neck
//   Keys       blue-print                        [none]
//   Drummer    black-slogan blue-plain feet-only [headphones] none round-neck
//   Guitarist  emblem-shorts                     [headphones] none
//              emblem-long blue-tartan           [none]
//   Bassist    green-comic                       [none] sunglasses sunglasses-cable
//              green-comic-cable                 [sunglasses-cable]
//   SecondMan  charcoal-flag                     [none]
//
// The singer keeps his glasses on in all of his.
namespace Avenger::Characters
{
FigureOptions castFigure(CastMember member);

struct CastOutfit
{
    std::string_view id;

    // FigurePose::outfit. Two names may share one: "feet-only" is what the
    // drummer wears with "blue-plain", "green-comic-cable" is "green-comic".
    int index = 0;

    // What is worn on the head with it.
    std::string_view accessories;
};

// Of FigurePose::accessories.
struct CastAccessories
{
    std::string_view id;
    HeadAccessories worn;
};

Vector<CastOutfit> outfitsOf(CastMember member);
Vector<CastAccessories> accessoriesOf(CastMember member);

// The numbers behind the names. They throw std::invalid_argument for a name the
// person does not have.
int outfitOf(CastMember member, std::string_view outfit);
int accessoryOf(CastMember member, std::string_view accessories);

// Both at once. Without accessories the ones that go with the outfit.
void dress(FigurePose& pose,
           CastMember member,
           std::string_view outfit,
           std::string_view accessories = {});

// The same for a figure that is posed already, in a take's blocking.
void dress(StagePose& stage,
           const FigureParts& figure,
           CastMember member,
           std::string_view outfit,
           std::string_view accessories = {});
} // namespace Avenger::Characters
