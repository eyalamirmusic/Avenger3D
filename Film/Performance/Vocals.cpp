#include "Film/Performance/Vocals.h"

#include "Film/Characters/HandPose.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>

namespace Avenger::Performance
{
namespace
{
using namespace Characters;

constexpr auto toDegrees = 180.f / std::numbers::pi_v<float>;
constexpr auto sides = std::array {Side::Left, Side::Right};

// ---------------------------------------------------------------------------
// The score: the original's mouth, looked at every third frame (0.12 s).
//
//   .  closed               -  just parted          s  parted, teeth
//   e  half open            i  wide, teeth apart    G  the same, a snarl
//   a  open                 A  wide open            X  a scream
//   o  round                O  large and round      u  pursed
//   ?  not seen but sung: made from the voice band
//
// Between the phrases nobody sees him, or his mouth is shut.
constexpr auto phrases = std::to_array<SungPhrase>({
    // 36.60, the first verse
    {305, ".oooe-ee.ooooeee-.-eeaaaa??-."},
    {334, "a-Ge..-eeu-eeeess--e.e."},
    {357, "aa-.aAaesseeee."},
    {372, "ooooooe.oOOOOOoe.-eooooo-uu-"},
    {400, "GGii-.asaaose---ei-e.."},
    {422, "-eeeeeeeaae.."},
    {435, "-eseeeeeeee-."},
    // 58.08
    {484, "-eaaAaa-u---eeeeeeeeeeeeeee.."},
    {513, "--s--.-.siaAaaaaAaiG--."},
    {536, "-ooo-u-..."},
    {546, "---iaaAAAAAAueaaaaaaaiieaaaaaaa-."},
    {580, "o-eo-eeiiaes-uu-o.--."},
    {601, "--ee-ee.-.ai.iii"},
    // 74.04, the chorus
    {617, "AAAAaa-aaeoaaeAAA--e-eo--ee-."},
    {646, "a-.oo.iae--o--."},
    {661, "uaoOOo-aaaaaae--."},
    {678, "eAAAeeueAaAOOe--.a-aaa.-aAOAAA-aAa."},
    // 91.80, the second verse
    {765, "-Aia.aei.-ueaeiio-e??-."},
    {809, "-aieo.eeu-eeo-eiiei."},
    {851, "-aiu.aeue--aiioaiAAaaa."},
    {874, "iieiA-aGGGGGOueiio-ai."},
    // 107.64
    {897, "-aAAaAAaeaaaeaaaAAae-e-iAaeaa-aaaeaaiaee-"},
    {944, "-aAa-.AAoooeueuuAAAe-e-e-ee--."},
    {974, "e--e--eaoaaAAAaaeaAeeeeeee----oooooeieaaaaaaaieei-s"},
    // 123.00, quiet
    {1025, "eeeiiae-ieeee-e--------ieeeeeeeeiee-."},
    {1063, "e--.-u------------------------eoOOo-"},
    {1104, "uu--.------."},
    {1116, "Oooueeeeaaeaaeaaaeeee-"},
    // 136.56, one long note; seen until 137.6 and from 142.5 to 144.5
    {1138, "aXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXAe-"},
    // 147.96, the last chorus
    {1233, "-AAAaia.oO-oaeeaAAGeiueeieae."},
    {1262, "ea-eaiiaae.ia-aee-iae-aA."},
    {1287, "aae-ea-aAAaia."},
    {1301, "-ieeeiiiaGGaaiieaaiaeeeii-"},
    {1327, "XXXXXXXiAAoeAAaAAA-a."},
    {1348, "-aaaiaa.aAa-ee-aAa."},
    {1367, "-OooieoAAOo.aaaeei-eiiaAaaoa"},
    {1395, "O-eeeaAa--ea-."},
    {1409, "iiuAAAAaoaeaAa-."},
});

// The mouth alone: brows and lids move more slowly, by the power.
FacePose shapeOf(char letter)
{
    switch (letter)
    {
        case '-':
            return {.jawOpen = 0.07f, .mouthWide = 0.05f, .lowerLipDrop = 0.2f};
        case 's':
            return {.jawOpen = 0.07f,
                    .mouthWide = 0.4f,
                    .upperLipRaise = 0.35f,
                    .lowerLipDrop = 0.5f};
        case 'i':
            return {.jawOpen = 0.16f,
                    .mouthWide = 0.4f,
                    .upperLipRaise = 0.4f,
                    .lowerLipDrop = 0.35f};
        case 'G':
            return {.jawOpen = 0.2f,
                    .mouthWide = 0.65f,
                    .upperLipRaise = 0.85f,
                    .lowerLipDrop = 0.75f};
        case 'e':
            return {.jawOpen = 0.27f,
                    .mouthWide = 0.08f,
                    .upperLipRaise = 0.25f,
                    .lowerLipDrop = 0.05f};
        case 'a':
            return {.jawOpen = 0.5f, .mouthRound = 0.12f, .upperLipRaise = 0.12f};
        case 'A':
            return {.jawOpen = 0.7f, .mouthRound = 0.12f, .upperLipRaise = 0.2f};
        case 'X':
            return {.jawOpen = 0.9f, .mouthWide = 0.1f, .upperLipRaise = 0.4f, .lowerLipDrop = 0.1f};
        case 'o':
            return {.jawOpen = 0.43f, .mouthRound = 0.5f};
        case 'O':
            return {.jawOpen = 0.64f, .mouthRound = 0.5f};
        case 'u':
            return {.jawOpen = 0.12f, .mouthRound = 0.9f};
        default:
            return {};
    }
}

float powerOf(char letter)
{
    switch (letter)
    {
        case ' ':
            return 0.f;
        case '.':
            return 0.12f;
        case '-':
            return 0.18f;
        case 's':
        case 'u':
            return 0.35f;
        case 'a':
        case 'O':
        case 'G':
            return 0.72f;
        case 'A':
            return 0.9f;
        case 'X':
            return 1.f;
        default:
            return 0.45f;
    }
}

float screamOf(char letter)
{
    if (letter == 'X')
        return 1.f;

    return letter == 'G' ? 0.8f : letter == 'A' ? 0.35f : 0.f;
}

// The score's letter at a key, a space between the phrases.
char letterAt(int key)
{
    auto next = std::upper_bound(phrases.begin(),
                                 phrases.end(),
                                 key,
                                 [](int k, const SungPhrase& phrase)
                                 { return k < phrase.firstKey; });

    if (next == phrases.begin())
        return ' ';

    const auto& phrase = *(next - 1);
    auto i = static_cast<std::size_t>(key - phrase.firstKey);
    return i < phrase.mouth.size() ? phrase.mouth[i] : ' ';
}

// ---------------------------------------------------------------------------
// Curves

float smoothStep(double from, double to, double value)
{
    auto share = static_cast<float>(std::clamp((value - from) / (to - from), 0.0, 1.0));
    return share * share * (3.f - 2.f * share);
}

float wave(double time, double perSecond, double phase = 0.0)
{
    return static_cast<float>(
        std::sin(2.0 * std::numbers::pi * (time * perSecond + phase)));
}

// The same number from 0 to 1 for the same n.
float chance(std::int64_t n)
{
    auto bits = static_cast<std::uint64_t>(n) + 0x9e3779b97f4a7c15ull;
    bits = (bits ^ (bits >> 30)) * 0xbf58476d1ce4e5b9ull;
    bits = (bits ^ (bits >> 27)) * 0x94d049bb133111ebull;
    return static_cast<float>((bits ^ (bits >> 31)) >> 40) / 16777216.f;
}

// Something of each letter, averaged around a time.
template <typename ValueOf>
float averageOver(double time, double width, ValueOf valueOf)
{
    auto middle = time / mouthKeySeconds;
    auto reach = 3.0 * width / mouthKeySeconds;
    auto sum = 0.0;
    auto weights = 0.0;

    for (auto key = static_cast<int>(std::ceil(middle - reach)); key <= middle + reach; ++key)
    {
        auto off = (key - middle) * mouthKeySeconds / width;
        auto weight = std::exp(-0.5 * off * off) - std::exp(-4.5);
        sum += weight * valueOf(letterAt(key));
        weights += weight;
    }

    return static_cast<float>(sum / weights);
}

float voiceAt(const SongMap& song, double time)
{
    auto sum = 0.f;

    for (int i = -2; i <= 2; ++i)
        sum += song.energy(SongBand::Voice, time + 0.03 * i);

    return sum / 5.f;
}

// ---------------------------------------------------------------------------
// The mouth

// Sung, but not to be seen: one shape per syllable, as open as the voice is
// loud, and nearly shut just before the next.
FacePose shapeFromVoice(const SongMap& song, double time)
{
    constexpr char vowels[] = {'a', 'e', 'o', 'i', 'a', 'e', 'u'};
    auto syllable = song.previousOnset(SongBand::Voice, time + 0.05, 0.15f);
    auto vowel = 'e';

    if (syllable)
    {
        auto which = chance(std::llround(syllable->time * 1000.0));
        vowel = vowels[static_cast<int>(which * 6.99f)];
    }

    auto loud = std::sqrt(std::clamp(1.6f * voiceAt(song, time), 0.f, 1.f));

    if (auto next = song.nextOnset(SongBand::Voice, time + 0.05, 0.3f))
        loud *= 0.35f + 0.65f * smoothStep(0.0, 0.12, next->time - time - 0.05);

    return blend(shapeOf('-'), shapeOf(vowel), loud);
}

FacePose keyAt(const SongMap& song, int key)
{
    auto letter = letterAt(key);
    return letter == '?' ? shapeFromVoice(song, key * mouthKeySeconds) : shapeOf(letter);
}

// Through the keys without ever passing them, so a shut mouth stays shut.
float through(const std::array<float, 4>& keys, float t)
{
    auto slopeAt = [&](int i)
    {
        auto before = keys[static_cast<std::size_t>(i)] - keys[static_cast<std::size_t>(i - 1)];
        auto after = keys[static_cast<std::size_t>(i + 1)] - keys[static_cast<std::size_t>(i)];
        return before * after <= 0.f ? 0.f : 2.f * before * after / (before + after);
    };

    auto t2 = t * t;
    auto t3 = t2 * t;
    return (2.f * t3 - 3.f * t2 + 1.f) * keys[1] + (t3 - 2.f * t2 + t) * slopeAt(1)
           + (3.f * t2 - 2.f * t3) * keys[2] + (t3 - t2) * slopeAt(2);
}

// ---------------------------------------------------------------------------
// The body

Vec3 pointIn(const TRS& placement, const Vec3& point)
{
    return placement.translation + placement.rotation * (point * placement.scale);
}

Vec3 pointInside(const TRS& placement, const Vec3& point)
{
    auto off = placement.rotation.conjugate() * (point - placement.translation);
    return off / placement.scale.x;
}

void turnMore(Pose& body, Joint joint, const Quat& turn)
{
    body[joint] = body[joint] * turn;
}

// Hits of the snare, as nods that are deepest on the hit.
float accentAt(const SongMap& song, double time)
{
    constexpr auto reach = 0.36;
    auto sum = 0.f;
    auto hit = song.nextOnset(SongBand::Snare, time - reach, 0.3f);

    while (hit && hit->time < time + reach)
    {
        auto off = (time - hit->time) / 0.085;
        sum += hit->strength * static_cast<float>(std::exp(-off * off));
        hit = song.nextOnset(SongBand::Snare, hit->time, 0.3f);
    }

    return std::min(sum, 1.2f);
}

// The air he takes: up before a phrase, given back while he sings.
float breathAt(double time)
{
    auto breath = 0.25f + 0.2f * wave(time, 0.27);

    for (const auto& phrase: phrases)
    {
        auto start = phrase.getStart();

        if (time > start - 0.5 && time < start + 1.6)
            breath += (1.f - breath) * smoothStep(start - 0.5, start - 0.04, time)
                      * smoothStep(start + 1.6, start, time);
    }

    return breath;
}

// What a scream that lasts does to him: nothing in a short shout.
struct Tremor
{
    float strength = 0.f;

    // Shaking, about -1 to 1 each: up and down, to the sides, and the jaw.
    Vec3 quick;

    // Slow pushes for more air, -1 to 1.
    float surge = 0.f;
};

Tremor tremorAt(double time)
{
    auto strength = smoothStep(0.7, 1.0, averageOver(time, 0.4, screamOf));

    // It swells and dies down, so that it does not look like a machine.
    auto uneven = strength * (0.65f + 0.35f * wave(time, 0.71, 0.2));
    return {.strength = strength,
            .quick = Vec3 {0.6f * wave(time, 6.1) + 0.4f * wave(time, 8.3, 0.3),
                           0.6f * wave(time, 5.3, 0.4) + 0.4f * wave(time, 7.4, 0.1),
                           0.5f * wave(time, 6.7, 0.6) + 0.5f * wave(time, 9.1, 0.2)}
                     * uneven,
            .surge = strength * (0.65f * wave(time, 0.52, 0.3) + 0.35f * wave(time, 0.89))};
}

struct Blended
{
    SingerManner manner;
    bool looks = false;
};

float strengthOf(const SingerMoment& moment, double time)
{
    auto ease = std::max(moment.ease, 1e-3);
    return smoothStep(moment.from, moment.from + ease, time)
           * smoothStep(moment.to, moment.to - ease, time);
}

// Everything but the gestures; `ahead` is where the base pose looks.
Blended mannerAt(const Singing& how, double time, const Vec3& ahead)
{
    auto result = Blended {how.manner, how.manner.look.has_value()};
    auto& sum = result.manner;
    auto look = how.manner.look.value_or(ahead);

    for (const auto& moment: how.moments)
    {
        auto amount = strengthOf(moment, time);
        const auto& extra = moment.manner;
        sum.chinUp += amount * extra.chinUp;
        sum.tilt += amount * extra.tilt;
        sum.turn += amount * extra.turn;
        sum.lean += amount * extra.lean;
        sum.frown += amount * extra.frown;
        sum.stare += amount * extra.stare;
        sum.smile += amount * extra.smile;
        sum.eyesShut += amount * extra.eyesShut;

        if (extra.look)
        {
            look = lerp(look, *extra.look, amount);
            result.looks = true;
        }
    }

    sum.look = look;
    return result;
}

struct GestureShape
{
    // The wrist from the shoulder joint, for the left arm, in the root space.
    Vec3 wrist;
    Vec3 fingers;
    Vec3 palm;
    HandPose hand;
};

GestureShape shapeOf(SingerGesture gesture)
{
    switch (gesture)
    {
        case SingerGesture::ArmsWide:
            return {{0.31f, -0.3f, 0.24f}, {0.7f, 0.3f, 0.65f}, {-0.1f, 0.8f, 0.5f}, openHand(0.7f)};
        case SingerGesture::Fists:
            return {{0.05f, -0.16f, 0.3f}, {-0.1f, 1.f, 0.1f}, {-0.5f, 0.f, -0.85f}, fistHand()};
        case SingerGesture::RaisedPalm:
            return {{0.14f, 0.02f, 0.3f}, {0.05f, 1.f, 0.1f}, {0.f, -0.1f, 1.f}, openHand(0.5f)};
        case SingerGesture::OpenHands:
        case SingerGesture::None:
            break;
    }

    return {{0.13f, -0.27f, 0.3f}, {0.45f, 0.8f, 0.5f}, {-0.6f, 0.45f, 0.55f}, openHand(0.55f)};
}

void addGesture(const BodySkeleton& skeleton,
                FigurePose& pose,
                const SingerManner& manner,
                float amount,
                const Vec3& life)
{
    if (manner.gesture == SingerGesture::None || amount <= 0.f)
        return;

    auto shape = shapeOf(manner.gesture);
    auto joints = placementsOf(skeleton, pose.body);

    for (auto side: sides)
    {
        if (manner.gestureSide && *manner.gestureSide != side)
            continue;

        auto sign = signOf(side);
        auto mirror = [sign](const Vec3& v) { return Vec3 {sign * v.x, v.y, v.z}; };

        // The hands are never quite in step.
        auto swing = Vec3 {life.x, sign > 0.f ? life.y : 0.6f * life.y, life.z};
        auto shoulder = joints[indexOf(on(side, Joint::LeftUpperArm))].translation;
        auto target = ArmTarget {};
        target.position = shoulder + mirror(shape.wrist * skeleton.scale + swing);
        target.rotation = handTurn(normalize(mirror(shape.fingers)), normalize(mirror(shape.palm)));
        target.collar = 0.5f;

        auto reached = pose.body;
        reachWrist(skeleton, reached, side, target);

        for (auto joint: {Joint::LeftCollar,
                          Joint::LeftUpperArm,
                          Joint::LeftForearm,
                          Joint::LeftForearmTwist,
                          Joint::LeftHand})
        {
            auto turned = on(side, joint);
            pose.body[turned] = slerp(pose.body[turned], reached[turned], amount);
        }

        pose.hand(side) = blended(pose.hand(side), shape.hand, amount);
    }
}

// Leans and shifts the trunk until the lips are back, but for a little freedom.
// The feet stay.
void keepMouthAt(const FigureParts& player,
                 FigurePose& pose,
                 const Pose& base,
                 const Vec3& stagePoint,
                 float freedom)
{
    const auto& skeleton = player.body.skeleton;
    auto point = pointInside(pose.place, stagePoint);
    auto mouth = [&] { return pointInside(pose.place, pointsOf(player, pose).mouth.translation); };
    auto off = mouth() - point;
    auto far = length(off);

    if (far < 1e-5f)
        return;

    auto kept = freedom > 1e-4f ? freedom * std::tanh(far / freedom) : 0.f;
    auto goal = point + off * (kept / far);
    auto pelvisHeight = placementsOf(skeleton, pose.body)[indexOf(Joint::SpineLow)].translation.y;

    for (int i = 0; i < 3; ++i)
    {
        auto at = mouth();
        auto lever = std::max(at.y - pelvisHeight, 0.2f) * 0.75f;
        auto limit = [](float degrees) { return std::clamp(degrees, -14.f, 14.f); };
        leanTorso(pose.body,
                  limit((goal.z - at.z) / lever * toDegrees),
                  limit((goal.x - at.x) / lever * toDegrees));
    }

    auto shift = goal - mouth();
    pose.body.pelvis += shift;

    auto standing = placementsOf(skeleton, base);

    for (auto side: sides)
    {
        auto knee = standing[indexOf(on(side, Joint::LeftShin))].translation;
        const auto& ankle = standing[indexOf(on(side, Joint::LeftFoot))];
        placeFoot(skeleton,
                  pose.body,
                  side,
                  {.position = pointIn(ankle, {0.f, -skeleton.ankleHeight, 0.f}),
                   .rotation = ankle.rotation,
                   .kneeHint = knee + Vec3 {0.f, 0.f, 0.4f}});
    }
}

// The eyes do what the head leaves.
void turnEyesTo(const FigureParts& player, FigurePose& pose, const Vec3& point)
{
    auto points = pointsOf(player, pose);
    auto from = (points.eyes[0] + points.eyes[1]) * 0.5f;
    auto to = points.mouth.rotation.conjugate() * (point - from);
    auto far = length(to);

    if (far < 1e-3f)
        return;

    to = to / far;
    auto ahead = smoothStep(-0.1, 0.35, to.z);
    auto deep = std::max(to.z, 0.05f);
    pose.face.gaze = {
        std::clamp(std::atan2(to.x, deep) * toDegrees, -30.f, 30.f) * ahead,
        std::clamp(std::atan2(to.y, std::hypot(to.x, deep)) * toDegrees, -20.f, 20.f) * ahead};
}

float blinksAt(const Singing& how, double time)
{
    auto shut = 0.f;

    for (auto blink: how.blinks)
        shut = std::max(shut, blinkAt(time - blink));

    if (how.blinkEvery <= 0.f)
        return shut;

    auto turn = static_cast<std::int64_t>(std::floor(time / how.blinkEvery));
    auto start = (static_cast<double>(turn) + 0.1 + 0.7 * chance(turn)) * how.blinkEvery;
    return std::max(shut, blinkAt(time - start));
}
} // namespace

double SungPhrase::getEnd() const
{
    return (firstKey + static_cast<int>(mouth.size()) - 1) * mouthKeySeconds;
}

std::span<const SungPhrase> sungPhrases()
{
    return phrases;
}

bool isSinging(double filmTime)
{
    return std::ranges::any_of(phrases,
                               [filmTime](const SungPhrase& phrase) {
                                   return filmTime >= phrase.getStart()
                                          && filmTime <= phrase.getEnd();
                               });
}

float singingPower(double filmTime)
{
    return averageOver(filmTime, 0.2, powerOf);
}

FacePose sungMouth(double filmTime, const SongMap& song)
{
    auto position = filmTime / mouthKeySeconds;
    auto key = static_cast<int>(std::floor(position));

    // A shape stays a moment and then goes: closer to the original's frames
    // between the keys than moving all the time.
    auto t = std::max(static_cast<float>(position - key) - 0.15f, 0.f) / 0.85f;
    FacePose keys[4];

    for (int i = 0; i < 4; ++i)
        keys[i] = keyAt(song, key - 1 + i);

    auto channel = [&](float FacePose::* value)
    { return through({keys[0].*value, keys[1].*value, keys[2].*value, keys[3].*value}, t); };

    auto mouth = FacePose {};
    mouth.jawOpen = channel(&FacePose::jawOpen);
    mouth.mouthWide = channel(&FacePose::mouthWide);
    mouth.mouthRound = channel(&FacePose::mouthRound);
    mouth.smile = channel(&FacePose::smile);
    mouth.upperLipRaise = channel(&FacePose::upperLipRaise);
    mouth.lowerLipDrop = channel(&FacePose::lowerLipDrop);

    // A held note is never held quite still. Shut lips stay out of it.
    auto open = std::clamp(4.f * mouth.jawOpen, 0.f, 1.f);
    auto voice = song.isEmpty() ? 0.36f : voiceAt(song, filmTime);
    auto alive = 0.22f * (voice - 0.36f) + 0.035f * wave(filmTime, 5.3)
                 + 0.05f * wave(filmTime, 1.7, 0.2);
    mouth.jawOpen *= 1.f + open * alive;
    mouth.mouthWide *= 1.f + open * 0.12f * wave(filmTime, 2.3, 0.4);
    return mouth;
}

FigurePose sing(const FigureParts& player,
                const FigurePose& base,
                double filmTime,
                const Singing& how)
{
    const auto& song = how.song ? *how.song : theSong();
    const auto& skeleton = player.body.skeleton;
    auto resting = pointsOf(player, base).mouth;
    auto [manner, looks] =
        mannerAt(how, filmTime, pointIn(resting, {0.f, 0.07f, 1.5f}));

    auto isHeard = !how.isWaiting;
    auto power = isHeard ? singingPower(filmTime) : 0.f;
    auto scream = isHeard ? averageOver(filmTime, 0.12, screamOf) : 0.f;
    auto held = smoothStep(0.62, 0.95, averageOver(filmTime, 0.3, powerOf)) * (isHeard ? 1.f : 0.f);
    auto breath = isHeard ? breathAt(filmTime) : 0.4f + 0.4f * wave(filmTime, 0.27);
    auto accent = accentAt(song, filmTime);
    auto move = how.movement;
    auto mouth = isHeard ? blend({}, sungMouth(filmTime, song), how.intensity) : FacePose {};

    auto pose = base;
    auto& body = pose.body;

    // The trunk: weight from foot to foot, air in the chest, into the loud notes.
    auto sway = 0.7f * wave(filmTime, 0.21) + 0.3f * wave(filmTime, 0.37, 0.3);
    auto rock = 0.6f * wave(filmTime, 0.44, 0.1) + 0.4f * wave(filmTime, 0.31, 0.6);
    leanTorso(body,
              manner.lean + move * (1.2f * rock * (0.4f + power) + 2.2f * power + 0.8f * accent),
              move * 1.1f * sway,
              move * 1.4f * wave(filmTime, 0.17, 0.45));
    turnMore(body, Joint::Chest, turnX(-2.4f * breath));

    for (auto side: sides)
        turnMore(body,
                 on(side, Joint::LeftCollar),
                 turnZ(signOf(side) * (3.2f * breath + 2.f * move * power)));

    if (looks)
        lookAt(player, pose, *manner.look, {.chest = 0.1f, .head = 0.85f});

    // The head: back and forward with the notes, down on the accents, never
    // twice the same.
    auto chin = manner.chinUp
                + move
                      * (5.f * power + 3.5f * held + 5.f * mouth.jawOpen - 2.2f * accent
                         + 1.1f * wave(filmTime, 0.53, 0.25) - 1.5f);
    auto turn = manner.turn
                + move
                      * (1.6f * wave(filmTime, 0.29, 0.7)
                         + 2.2f * (0.3f + power) * wave(filmTime, 0.83, 0.15));
    auto tilt = manner.tilt
                + move
                      * (2.2f * wave(filmTime, 0.23, 0.35)
                         + 2.4f * (0.3f + power) * wave(filmTime, 0.61));

    // A loud voice shakes a little.
    chin += move * 0.35f * held * wave(filmTime, 5.6);

    // A long scream shakes the head, never evenly, drives it slowly back and
    // drops the jaw further than a shout has the time to.
    auto tremor = isHeard ? tremorAt(filmTime) : Tremor {};
    chin += move * (0.5f * tremor.quick.x + 3.f * tremor.surge);
    turn += move * (0.6f * tremor.quick.y + 2.2f * tremor.strength * wave(filmTime, 0.47, 0.1));
    tilt += move * (0.35f * tremor.quick.z + 2.f * tremor.strength * wave(filmTime, 0.36, 0.55));
    mouth.jawOpen += how.intensity
                     * (0.045f * tremor.quick.z + 0.05f * tremor.surge + 0.25f * tremor.strength);

    // The neck pushes the face forward, which the head takes back.
    auto push = move * 5.f * power;
    auto turned = [&](float share, float bow)
    { return turnY(share * turn) * turnX(bow - share * chin) * turnZ(-share * tilt); };
    turnMore(body, Joint::Neck, turned(0.45f, push));
    turnMore(body, Joint::Head, turned(0.55f, -push));

    keepMouthAt(player,
                pose,
                base.body,
                how.mouth.value_or(resting.translation),
                how.mouthFreedom);

    // The arms, on the shoulders as they are now.
    auto life = Vec3 {0.012f * wave(filmTime, 0.41),
                      0.02f * power + 0.02f * accent + 0.012f * wave(filmTime, 0.71, 0.3),
                      0.012f * wave(filmTime, 0.57, 0.6)}
                * move;
    addGesture(skeleton, pose, how.manner, 1.f, life);

    for (const auto& moment: how.moments)
        addGesture(skeleton, pose, moment.manner, strengthOf(moment, filmTime), life);

    // The face.
    auto face = added(base.face, mouth);
    face.smile += manner.smile;

    // Air goes in through the mouth, where the score does not say otherwise.
    if (isHeard && letterAt(static_cast<int>(std::lround(filmTime / mouthKeySeconds))) == ' ')
    {
        for (const auto& phrase: phrases)
        {
            auto start = phrase.getStart();
            auto gasp = smoothStep(start - 0.42, start - 0.24, filmTime)
                        * smoothStep(start - 0.06, start - 0.2, filmTime);
            face = added(face, {.jawOpen = 0.13f, .lowerLipDrop = 0.12f}, gasp * how.intensity);
        }
    }

    auto effort = std::clamp(how.intensity, 0.f, 1.5f);
    auto raise = effort * power * (0.02f + 0.12f * wave(filmTime, 0.37, 0.8));
    auto knit = manner.frown + effort * 0.22f * std::min(1.f, 2.f * power);
    auto uneven = 0.07f + 0.05f * wave(filmTime, 0.19, 0.1);

    for (auto i: {0, 1})
        face.brows[i] += raise - knit + (i == 0 ? uneven : -uneven) * (0.4f + power);

    face.mouthWide += 0.05f * power * wave(filmTime, 0.9, 0.5);

    // Shouts strain the whole face, and a long scream comes in waves.
    auto strain = expression(Expression::Strain);
    auto straining = std::clamp(effort * scream * (1.f + 0.2f * tremor.surge), 0.f, 1.f);
    face.strain += straining * strain.strain;

    for (auto i: {0, 1})
        face.brows[i] += straining * strain.brows[i];

    auto squint = 0.12f * effort * power + straining * strain.lids[0] + 0.12f * effort * held;
    auto lids = squint * (1.f - 0.8f * std::min(manner.stare, 1.f)) - 0.16f * manner.stare;
    auto shut = std::max(std::clamp(manner.eyesShut, 0.f, 1.f), blinksAt(how, filmTime));

    for (auto& lid: face.lids)
        lid = std::min(1.f, lid + lids + (1.f - lids) * shut);

    pose.face = face;

    // The eyes flick about a little on what they look at.
    if (looks)
    {
        turnEyesTo(player, pose, *manner.look);
    }

    auto flick = static_cast<std::int64_t>(std::floor(filmTime / 0.9));
    auto settle = smoothStep(0.0, 0.06, filmTime - 0.9 * static_cast<double>(flick));
    auto spot = [](std::int64_t n)
    { return Vec2 {1.6f * (chance(2 * n) - 0.5f), 1.2f * (chance(2 * n + 1) - 0.5f)}; };
    pose.face.gaze += lerp(spot(flick - 1), spot(flick), settle);
    return pose;
}
} // namespace Avenger::Performance
