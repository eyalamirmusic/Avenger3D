#pragma once

#include <MakeASound/Files/AudioFileLoading.h>

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

namespace Avenger
{
// What can be told apart in the stereo mix. They are ranges of the mix and not
// instruments: see docs/claude/song-map.md for how far each can be trusted.
enum class SongBand
{
    // Low thump that comes with a beater click.
    Kick,
    // 200-800 Hz and 3-10 kHz hit together: the snare, and toms.
    Snare,
    // 7-16 kHz.
    Cymbals,
    // 60-250 Hz. Its energy leaves out short hits.
    Bass,
    // 300 Hz-3 kHz, everything there.
    Guitar,
    // 400 Hz-3 kHz, only what differs between left and right.
    Wide,
    // 1-4 kHz, only what is louder in the centre. Its energy leaves out short
    // hits.
    Voice,
    // 40 Hz-16 kHz.
    Full
};

inline constexpr auto numSongBands = 8;

struct SongOnset
{
    // When the attack starts, in film seconds.
    double time = 0.0;

    // 0 to 1, against the band's own strong hits.
    float strength = 0.f;
};

// What can be heard in a piece of music at any time of it. Building one reads
// the whole piece; the queries are cheap, change nothing and may be called from
// any thread. Before the start and after the end everything is silent.
class SongMap
{
public:
    // Silence that lasts no time.
    SongMap() = default;

    explicit SongMap(const MakeASound::Files::LoadedAudio& audio);

    // Empty when there is no such file or it cannot be read.
    explicit SongMap(const MakeASound::FilePath& path);
    explicit SongMap(MakeASound::Span<const std::uint8_t> fileBytes);

    // Mono, or left and right.
    SongMap(const MakeASound::Buffer& samples, double sampleRate);

    bool isEmpty() const { return duration <= 0.0; }
    double getDuration() const { return duration; }

    // How loud the band is, 0 to 1 across the track.
    float energy(SongBand band, double time) const;

    // How hard the band is being struck, 0 to 1. It rises a little before the
    // onset it belongs to.
    float onsetStrength(SongBand band, double time) const;

    // In order of time.
    const std::vector<SongOnset>& onsets(SongBand band) const;

    // The first one after time, and the last one at or before it, leaving out
    // those weaker than minimumStrength.
    std::optional<SongOnset>
        nextOnset(SongBand band, double time, float minimumStrength = 0.f) const;
    std::optional<SongOnset>
        previousOnset(SongBand band, double time, float minimumStrength = 0.f) const;

    // 1 at an onset, easing out to 0 over decaySeconds. The same for weak and
    // strong ones: multiply by previousOnset()'s strength to tell them apart.
    float pulse(SongBand band, double time, double decaySeconds) const;

    // Onsets per second in the windowSeconds centred on time.
    float activity(SongBand band, double time, double windowSeconds) const;

    // The position in the grid of sixteenth notes: a whole number when one falls
    // on time, its fraction the way to the next. Empty where the music follows
    // no steady grid. Bars and beats are not known, so no sixteenth is special.
    std::optional<double> sixteenthAt(double time) const;

    // The film time of a sixteenth, and the time between two. 0 without a grid.
    double timeOfSixteenth(double position) const;
    double getSixteenthDuration() const { return grid.step; }

private:
    struct Band
    {
        std::vector<float> energy;
        std::vector<float> onsetStrength;
        std::vector<SongOnset> onsets;
    };

    struct Grid
    {
        double step = 0.0;
        double origin = 0.0;
        double start = 0.0;
        double end = 0.0;
    };

    void analyse(const MakeASound::Buffer& samples, double sampleRate);
    void findGrid();

    const Band& get(SongBand band) const;
    bool contains(double time) const { return time >= 0.0 && time < duration; }
    float valueAt(const std::vector<float>& curve, double time) const;

    std::array<Band, numSongBands> bands;
    Grid grid;
    double duration = 0.0;
    double framesPerSecond = 0.0;
};

// The film's own music, analysed the first time it is asked for. Empty in a
// program that does not carry the track, such as the tests.
const SongMap& theSong();
} // namespace Avenger
