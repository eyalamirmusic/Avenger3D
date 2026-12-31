#include "Film/Audio/SongMap.h"

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <random>
#include <vector>

using namespace nano;
using namespace Avenger;

namespace
{
constexpr auto rate = 48000.0;

constexpr auto allBands = std::array {SongBand::Kick,
                                      SongBand::Snare,
                                      SongBand::Cymbals,
                                      SongBand::Bass,
                                      SongBand::Guitar,
                                      SongBand::Wide,
                                      SongBand::Voice,
                                      SongBand::Full};

using Times = std::vector<double>;

MakeASound::Buffer silence(double seconds)
{
    auto buffer = MakeASound::Buffer {};
    buffer.setSize(2, static_cast<int>(seconds * rate));
    buffer.clear();
    return buffer;
}

// The same decaying sound in both channels from each time on.
template <typename Sound>
SongMap songOf(double seconds, const Times& times, double decay, Sound sound)
{
    auto buffer = silence(seconds);

    for (auto time: times)
    {
        auto start = static_cast<int>(std::lround(time * rate));
        auto end = std::min(buffer.getNumSamples(),
                            start + static_cast<int>(6.0 * decay * rate));

        for (int i = start; i < end; ++i)
        {
            auto since = (i - start) / rate;
            auto value = static_cast<float>(sound(since) * std::exp(-since / decay));
            buffer.getChannel(0)[i] += value;
            buffer.getChannel(1)[i] += value;
        }
    }

    return {buffer, rate};
}

SongMap kicksAt(const Times& times, double seconds = 6.0)
{
    return songOf(
        seconds,
        times,
        0.05,
        [](double since)
        { return 0.7 * std::sin(2.0 * std::numbers::pi * 60.0 * since); });
}

SongMap clicksAt(const Times& times, double seconds = 6.0)
{
    auto random = std::minstd_rand {1};
    auto noise = std::uniform_real_distribution {-0.8, 0.8};
    return songOf(
        seconds, times, 0.002, [&](double) { return noise(random); });
}

// White noise through a band pass at 9 kHz, which lets nothing through at 0 Hz.
SongMap hissesAt(const Times& times)
{
    auto random = std::minstd_rand {1};
    auto noise = std::uniform_real_distribution {-0.1, 0.1};
    auto turn = 2.0 * std::cos(2.0 * std::numbers::pi * 9000.0 / rate);
    auto inputs = std::array {0.0, 0.0};
    auto outputs = std::array {0.0, 0.0};

    return songOf(6.0,
                  times,
                  0.03,
                  [&](double)
                  {
                      constexpr auto radius = 0.95;
                      auto input = noise(random);
                      auto output = input - inputs[1] + radius * turn * outputs[0]
                                    - radius * radius * outputs[1];
                      inputs = {input, inputs[0]};
                      outputs = {output, outputs[0]};
                      return output;
                  });
}

bool areAt(const std::vector<SongOnset>& onsets, const Times& times)
{
    return std::equal(onsets.begin(),
                      onsets.end(),
                      times.begin(),
                      times.end(),
                      [](const SongOnset& onset, double time)
                      { return std::abs(onset.time - time) < 0.01; });
}

const SongMap& theTrack()
{
    static const auto song = SongMap {
        MakeASound::FilePath {AVENGER3D_ASSETS_DIR "/Audio/track.wav"}};
    return song;
}

bool hasOnsets(const SongMap& song, SongBand band, int fewest, int most)
{
    auto count = static_cast<int>(song.onsets(band).size());
    return count >= fewest && count <= most;
}

double meanEnergy(const SongMap& song, SongBand band, double from, double to)
{
    auto sum = 0.0;
    auto count = 0;

    for (auto time = from; time < to; time += 0.01, ++count)
        sum += song.energy(band, time);

    return sum / count;
}
} // namespace

auto clicksAreTimed = test("SongMap/clicksAreFoundWithinTenMilliseconds") = []
{
    auto times = Times {0.5, 1.013, 1.7, 2.222, 3.0, 4.505};
    auto song = clicksAt(times);

    check(areAt(song.onsets(SongBand::Full), times));
    check(areAt(song.onsets(SongBand::Cymbals), times));
    check(areAt(song.onsets(SongBand::Snare), times));
};

auto kicksAreLow = test("SongMap/lowBurstsAreKicksAndNotCymbals") = []
{
    auto times = Times {0.5, 1.0, 1.75, 2.5, 3.2};
    auto song = kicksAt(times);

    check(areAt(song.onsets(SongBand::Kick), times));
    check(song.onsets(SongBand::Cymbals).empty());
    check(song.onsets(SongBand::Snare).empty());
    check(song.energy(SongBand::Kick, 1.02) > 0.5f);
    check(song.energy(SongBand::Cymbals, 1.02) < 0.05f);
};

auto hissIsHigh = test("SongMap/highBurstsAreCymbalsAndNotKicks") = []
{
    auto times = Times {0.5, 1.0, 1.75, 2.5, 3.2};
    auto song = hissesAt(times);

    check(areAt(song.onsets(SongBand::Cymbals), times));
    check(song.onsets(SongBand::Kick).empty());
    check(song.energy(SongBand::Cymbals, 1.02) > 0.4f);
    check(song.energy(SongBand::Kick, 1.02) < 0.05f);
};

auto wideIsSide = test("SongMap/wideHearsOnlyWhatDiffersBetweenTheSides") = []
{
    auto buffer = silence(3.0);

    for (int i = 48000; i < 96000; ++i)
        buffer.getChannel(0)[i] = static_cast<float>(
            0.5 * std::sin(2.0 * std::numbers::pi * 1000.0 * i / rate));

    auto oneSided = SongMap {buffer, rate};
    check(oneSided.energy(SongBand::Wide, 1.5) > 0.9f);
    check(oneSided.energy(SongBand::Voice, 1.5) < 0.05f);

    buffer.getChannel(1).copyFrom(buffer.getChannel(0));
    auto centred = SongMap {buffer, rate};
    check(centred.energy(SongBand::Wide, 1.5) < 0.05f);
    check(centred.energy(SongBand::Voice, 1.5) > 0.9f);
};

auto lookingAround = test("SongMap/nextAndPreviousOnsets") = []
{
    auto song = kicksAt({1.0, 2.0});
    const auto& onsets = song.onsets(SongBand::Kick);
    check(onsets.size() == 2);

    auto first = onsets.front().time;
    auto second = onsets.back().time;

    check(!song.previousOnset(SongBand::Kick, 0.5));
    check(song.nextOnset(SongBand::Kick, 0.5)->time == first);

    // One that is now has already come.
    check(song.previousOnset(SongBand::Kick, first)->time == first);
    check(song.nextOnset(SongBand::Kick, first)->time == second);

    check(song.previousOnset(SongBand::Kick, 1.5)->time == first);
    check(song.previousOnset(SongBand::Kick, 5.0)->time == second);
    check(!song.nextOnset(SongBand::Kick, second));

    check(!song.nextOnset(SongBand::Kick, 0.5, 1.1f));
    check(!song.previousOnset(SongBand::Kick, 5.0, 1.1f));
};

auto pulseDecays = test("SongMap/pulseDecaysAfterAnOnset") = []
{
    auto song = kicksAt({1.0, 2.0});
    auto time = song.onsets(SongBand::Kick).front().time;
    auto pulseAfter = [&](double seconds)
    { return song.pulse(SongBand::Kick, time + seconds, 0.4); };

    check(pulseAfter(-0.1) == 0.f);
    check(pulseAfter(0.0) == 1.f);
    check(std::abs(pulseAfter(0.2) - 0.25f) < 1e-4f);
    check(pulseAfter(0.3) < pulseAfter(0.1));
    check(pulseAfter(0.5) == 0.f);
};

auto activityCounts = test("SongMap/activityIsOnsetsPerSecond") = []
{
    auto song = kicksAt({1.0, 1.5, 2.0, 2.5});

    check(std::abs(song.activity(SongBand::Kick, 1.75, 2.0) - 2.f) < 1e-4f);
    check(song.activity(SongBand::Kick, 4.5, 1.0) == 0.f);
};

auto silenceIsSilent = test("SongMap/silenceHasNoOnsets") = []
{
    auto song = SongMap {silence(2.0), rate};
    check(!song.isEmpty());

    for (auto band: allBands)
    {
        check(song.onsets(band).empty());
        check(song.energy(band, 1.0) == 0.f);
        check(song.onsetStrength(band, 1.0) == 0.f);
    }
};

auto outsideIsSilent = test("SongMap/isSilentOutsideTheTrack") = []
{
    auto song = kicksAt({0.0, 0.5, 0.95}, 1.0);

    for (auto band: allBands)
        for (auto time: {-0.01, 1.0, 50.0})
        {
            check(song.energy(band, time) == 0.f);
            check(song.onsetStrength(band, time) == 0.f);
            check(song.pulse(band, time, 1.0) == 0.f);
            check(song.activity(band, time, 1.0) == 0.f);
            check(!song.sixteenthAt(time));
        }

    auto nothing = SongMap {MakeASound::FilePath {"/no/such/file.wav"}};
    check(nothing.isEmpty());
    check(!nothing.nextOnset(SongBand::Full, 0.0));
};

auto gridIsFound = test("SongMap/steadyClicksHaveAGridAndIrregularOnesDoNot") = []
{
    auto steady = Times {};
    auto irregular = Times {};
    auto random = std::minstd_rand {7};
    auto gap = std::uniform_real_distribution {0.15, 0.45};

    // Not every sixteenth is played.
    for (int i = 0; i < 180; ++i)
        if (i % 7 != 3 && i % 5 != 2)
            steady.push_back(0.25 + 0.15 * i);

    for (auto time = 0.25; time < 29.0; time += gap(random))
        irregular.push_back(time);

    auto song = clicksAt(steady, 30.0);
    check(std::abs(song.getSixteenthDuration() - 0.15) < 1e-4);

    auto position = song.sixteenthAt(steady[50]);
    check(position.has_value());
    check(std::abs(*position - std::round(*position)) < 0.07);
    check(std::abs(song.timeOfSixteenth(*position) - steady[50]) < 1e-6);

    auto unsteady = clicksAt(irregular, 30.0);
    check(unsteady.getSixteenthDuration() == 0.0);
    check(!unsteady.sixteenthAt(10.0));
};

// The ranges below are what the track measured when this was written.
auto trackLoads = test("SongMap/trackHasTheFilmsLength") = []
{
    const auto& song = theTrack();
    check(std::abs(song.getDuration() - 196.77) < 1.0 / 25.0);

    for (auto band: allBands)
    {
        check(song.onsets(band).front().time > 0.3);
        check(std::is_sorted(song.onsets(band).begin(),
                             song.onsets(band).end(),
                             [](const SongOnset& a, const SongOnset& b)
                             { return a.time < b.time; }));
    }
};

auto trackCounts = test("SongMap/trackHasPlausibleOnsetCounts") = []
{
    const auto& song = theTrack();
    check(hasOnsets(song, SongBand::Kick, 370, 450));
    check(hasOnsets(song, SongBand::Snare, 300, 385));
    check(hasOnsets(song, SongBand::Cymbals, 620, 740));
    check(hasOnsets(song, SongBand::Bass, 680, 820));
    check(hasOnsets(song, SongBand::Guitar, 700, 855));
    check(hasOnsets(song, SongBand::Wide, 660, 805));
    check(hasOnsets(song, SongBand::Voice, 640, 785));
    check(hasOnsets(song, SongBand::Full, 690, 830));
};

auto trackGrid = test("SongMap/trackKeepsTo106BeatsPerMinute") = []
{
    const auto& song = theTrack();
    check(std::abs(15.0 / song.getSixteenthDuration() - 106.0) < 0.02);
    check(song.sixteenthAt(20.0).has_value());
    check(song.sixteenthAt(160.0).has_value());
    check(!song.sixteenthAt(190.0).has_value());

    auto onGrid = 0;
    auto total = 0;

    for (const auto& onset: song.onsets(SongBand::Kick))
        if (auto position = song.sixteenthAt(onset.time))
        {
            auto off = *position - std::round(*position);
            onGrid += std::abs(off) * song.getSixteenthDuration() < 0.02;
            ++total;
        }

    check(onGrid > 0.9 * total);
};

// The bass drum fills the picture from 11.72 to 13.64.
auto trackKicks = test("SongMap/trackKicksWhereTheBassDrumIsSeen") = []
{
    auto shown = std::vector<SongOnset> {};

    for (const auto& onset: theTrack().onsets(SongBand::Kick))
        if (onset.time >= 11.72 && onset.time < 13.64)
            shown.push_back(onset);

    check(areAt(shown, {11.811, 12.377, 12.943, 13.509}));
};

// The singer is first seen at 36.60.
auto trackVoice = test("SongMap/trackVoiceRisesWhereTheSingerAppears") = []
{
    const auto& song = theTrack();
    auto before = meanEnergy(song, SongBand::Voice, 6.0, 36.0);
    auto after = meanEnergy(song, SongBand::Voice, 36.6, 60.0);
    check(after > 1.6 * before);
};
