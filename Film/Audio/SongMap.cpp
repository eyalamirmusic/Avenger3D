#include "Film/Audio/SongMap.h"

#include <EACPModels/Files/BundledAssets.h>
#include <MakeASound/DSP/FFT.h>

#include <algorithm>
#include <cmath>
#include <complex>
#include <numbers>
#include <span>
#include <utility>

namespace Avenger
{
namespace
{
using MakeASound::Buffer;
using Curve = std::vector<float>;

constexpr auto analysisRate = 100.0;
constexpr auto windowSeconds = 0.04;

// An onset is a rise over this many frames.
constexpr auto riseFrames = 2;

struct Range
{
    double low = 0.0;
    double high = 0.0;
};

struct BandSettings
{
    // Onsets are at least this far apart.
    double spacing = 0.0;

    // How far a peak stands out from its surroundings, against a strong one.
    float threshold = 0.f;

    // Where the attack is looked for in detail, and how long it takes to show.
    Range attackRange;
    double attackSeconds = 0.0;

    // The energy is a running median over this many frames, 1 for none.
    int medianFrames = 1;
};

constexpr auto bandSettings = std::array<BandSettings, numSongBands> {{
    {0.10, 0.25f, {40.0, 200.0}, 0.012, 1},
    {0.10, 0.25f, {200.0, 6000.0}, 0.006, 1},
    {0.08, 0.20f, {7000.0, 16000.0}, 0.004, 1},
    {0.12, 0.25f, {60.0, 250.0}, 0.012, 13},
    {0.08, 0.20f, {300.0, 3000.0}, 0.006, 1},
    {0.08, 0.20f, {400.0, 3000.0}, 0.006, 1},
    {0.12, 0.25f, {500.0, 4000.0}, 0.008, 13},
    {0.08, 0.20f, {40.0, 16000.0}, 0.006, 1},
}};

int indexOf(SongBand band)
{
    return static_cast<int>(band);
}

// Rises are measured on this scale, where quiet detail counts for little and
// loud sounds count by their ratio.
float loudness(float magnitude)
{
    return std::log1p(1000.f * magnitude);
}

float valueAtShare(Curve values, double share)
{
    if (values.empty())
        return 0.f;

    auto place = values.begin()
                 + static_cast<std::ptrdiff_t>(
                     share * static_cast<double>(values.size() - 1));
    std::nth_element(values.begin(), place, values.end());
    return *place;
}

// One of the signals the mix is taken apart into, as magnitudes over time.
class Spectrogram
{
public:
    struct Frame
    {
        std::span<float> magnitudes;
        std::span<float> loudnesses;
        std::span<const float> earlierLoudnesses;
    };

    Spectrogram(int numBinsToUse, double binWidthToUse)
        : numBins(numBinsToUse)
        , binWidth(binWidthToUse)
        , magnitudes(static_cast<std::size_t>(numBins))
        , history(static_cast<std::size_t>(numBins * (riseFrames + 1)))
    {
    }

    std::span<float> getMagnitudes() { return magnitudes; }

    // After the frame's magnitudes are written.
    void advance()
    {
        ++frame;
        auto now = row(frame);

        for (auto i = std::size_t {0}; i < now.size(); ++i)
            now[i] = loudness(magnitudes[i]);
    }

    float power(Range range) const
    {
        auto sum = 0.f;

        for (auto i = first(range); i < last(range); ++i)
            sum += magnitudes[i] * magnitudes[i];

        return sum;
    }

    // How much louder the range became, per bin.
    float rise(Range range)
    {
        auto now = row(frame);
        auto earlier = row(frame + 1);
        auto sum = 0.f;

        for (auto i = first(range); i < last(range); ++i)
            sum += std::max(0.f, now[i] - earlier[i]);

        return sum / static_cast<float>(last(range) - first(range));
    }

private:
    std::size_t binOf(double frequency) const
    {
        auto bin = static_cast<int>(std::lround(frequency / binWidth));
        return static_cast<std::size_t>(std::clamp(bin, 1, numBins - 1));
    }

    std::size_t first(Range range) const { return binOf(range.low); }
    std::size_t last(Range range) const
    {
        return std::max(binOf(range.high), first(range) + 1);
    }

    std::span<float> row(int index)
    {
        auto start = static_cast<std::size_t>(index % (riseFrames + 1) * numBins);
        return std::span {history}.subspan(start, static_cast<std::size_t>(numBins));
    }

    int numBins = 0;
    double binWidth = 0.0;
    int frame = 0;
    Curve magnitudes;
    Curve history;
};

struct RawBand
{
    Curve power;
    Curve rise;
};

using RawBands = std::array<RawBand, numSongBands>;

// The low end alone cannot tell a kick from a bass note. A kick also clicks,
// and a snare or a tom is stronger above. A snare rattles, which a plucked note
// does not.
float kickRise(float low, float body, float click)
{
    auto clicking = 0.4f + 0.6f * std::min(1.f, click / 0.8f);
    auto lowest = std::clamp(2.f * low / (body + 1e-6f) - 0.5f, 0.f, 1.f);
    return low * clicking * lowest;
}

float snareRise(float low, float body, float noise)
{
    auto highest = std::clamp(2.f * body / (low + 1e-6f) - 0.6f, 0.f, 1.f);
    auto rattling = std::min(1.f, noise / 0.7f);
    return std::sqrt(body * noise) * highest * rattling;
}

class SpectralAnalysis
{
public:
    SpectralAnalysis(const Buffer& samplesToUse, double sampleRate, double hopToUse)
        : samples(samplesToUse)
        , hop(hopToUse)
        , fft(MakeASound::DSP::FFT::getNextSupportedSize(
              static_cast<int>(sampleRate * windowSeconds)))
        , spectrum(fft.makeSpectrum())
        , window(static_cast<std::size_t>(fft.getSize()))
        , signal(static_cast<std::size_t>(fft.getSize()))
        , middleMagnitudes(static_cast<std::size_t>(fft.getNumBins()))
        , sideMagnitudes(middleMagnitudes)
        , mix(fft.getNumBins(), sampleRate / fft.getSize())
        , side(mix)
        , centre(mix)
    {
        auto size = static_cast<double>(window.size());

        // Scaled so that a full scale sine measures 1.
        for (auto i = std::size_t {0}; i < window.size(); ++i)
            window[i] = static_cast<float>(
                (2.0 - 2.0 * std::cos(2.0 * std::numbers::pi * i / size)) / size);
    }

    RawBands run(int numFrames)
    {
        auto bands = RawBands {};

        for (auto& band: bands)
        {
            band.power.reserve(static_cast<std::size_t>(numFrames));
            band.rise.reserve(static_cast<std::size_t>(numFrames));
        }

        for (int i = 0; i < numFrames; ++i)
        {
            transform(static_cast<int>(std::lround(i * hop)));
            measure(bands);
        }

        return bands;
    }

private:
    void transform(int centreSample)
    {
        magnitudesOf(centreSample, 1.f, middleMagnitudes);
        magnitudesOf(centreSample, -1.f, sideMagnitudes);

        auto mixed = mix.getMagnitudes();
        auto sides = side.getMagnitudes();
        auto centres = centre.getMagnitudes();

        for (auto i = std::size_t {0}; i < mixed.size(); ++i)
        {
            auto middleOnly = middleMagnitudes[i];
            auto sideOnly = sideMagnitudes[i];
            mixed[i] = std::sqrt(middleOnly * middleOnly + sideOnly * sideOnly);
            sides[i] = sideOnly;
            centres[i] = std::max(0.f, middleOnly - sideOnly);
        }

        mix.advance();
        side.advance();
        centre.advance();
    }

    // Of left plus or minus right.
    void magnitudesOf(int centreSample, float rightSign, Curve& magnitudes)
    {
        auto start = centreSample - fft.getSize() / 2;
        auto left = samples.getChannel(0);
        auto right = samples.getChannel(std::min(1, samples.getNumChannels() - 1));
        auto numSamples = samples.getNumSamples();

        for (int i = 0; i < fft.getSize(); ++i)
        {
            auto place = static_cast<std::size_t>(i);
            auto index = start + i;
            auto inside = index >= 0 && index < numSamples;
            signal[place] =
                inside
                    ? 0.5f * (left[index] + rightSign * right[index]) * window[place]
                    : 0.f;
        }

        fft.forward({signal.data(), fft.getSize()}, spectrum);
        MakeASound::DSP::getMagnitudes(spectrum,
                                       {magnitudes.data(), fft.getNumBins()});
    }

    void measure(RawBands& bands)
    {
        auto add = [&](SongBand band, float power, float rise)
        {
            auto& target = bands[static_cast<std::size_t>(indexOf(band))];
            target.power.push_back(power);
            target.rise.push_back(rise);
        };

        auto addRange = [&](SongBand band, Spectrogram& source, Range range)
        { add(band, source.power(range), source.rise(range)); };

        constexpr auto lowRange = Range {40.0, 110.0};
        constexpr auto bodyRange = Range {200.0, 800.0};
        constexpr auto noiseRange = Range {3000.0, 10000.0};

        auto low = mix.rise(lowRange);
        auto body = mix.rise(bodyRange);
        auto noise = mix.rise(noiseRange);
        auto click = mix.rise({3000.0, 6000.0});

        // Any abrupt sound has some low end. A kick has a fair share of it all.
        constexpr auto fullRange = Range {40.0, 16000.0};
        auto lowPower = mix.power(lowRange);
        auto lowShare = lowPower / (mix.power(fullRange) + 1e-12f);
        auto thumping = std::min(1.f, 20.f * lowShare);

        add(SongBand::Kick, lowPower, kickRise(low, body, click) * thumping);
        add(SongBand::Snare, mix.power(noiseRange), snareRise(low, body, noise));
        addRange(SongBand::Cymbals, mix, {7000.0, 16000.0});
        addRange(SongBand::Bass, mix, {60.0, 250.0});
        addRange(SongBand::Guitar, mix, {300.0, 3000.0});
        addRange(SongBand::Wide, side, {400.0, 3000.0});
        addRange(SongBand::Voice, centre, {350.0, 1600.0});
        addRange(SongBand::Full, mix, fullRange);
    }

    const Buffer& samples;
    double hop = 0.0;
    MakeASound::DSP::FFT fft;
    MakeASound::DSP::Spectrum spectrum;
    Curve window;
    Curve signal;
    Curve middleMagnitudes;
    Curve sideMagnitudes;
    Spectrogram mix;
    Spectrogram side;
    Spectrogram centre;
};

Curve runningMedian(const Curve& values, int width)
{
    if (width <= 1)
        return values;

    auto result = Curve(values.size());
    auto size = static_cast<int>(values.size());
    auto around = Curve {};

    for (int i = 0; i < size; ++i)
    {
        auto from = values.begin() + std::max(0, i - width / 2);
        auto to = values.begin() + std::min(size, i + width / 2 + 1);
        around.assign(from, to);
        result[static_cast<std::size_t>(i)] = valueAtShare(around, 0.5);
    }

    return result;
}

Curve smoothed(const Curve& values)
{
    constexpr auto weights = std::array {0.06f, 0.24f, 0.4f, 0.24f, 0.06f};
    auto result = Curve(values.size());
    auto last = static_cast<int>(values.size()) - 1;

    for (int i = 0; i <= last; ++i)
        for (int k = 0; k < 5; ++k)
            result[static_cast<std::size_t>(i)] +=
                weights[static_cast<std::size_t>(k)]
                * values[static_cast<std::size_t>(std::clamp(i + k - 2, 0, last))];

    return result;
}

void scaleToOne(Curve& values, float full)
{
    for (auto& value: values)
        value = std::min(1.f, value / full);
}

Curve energyOf(const Curve& power, int medianFrames)
{
    auto level = Curve(power.size());
    std::transform(power.begin(),
                   power.end(),
                   level.begin(),
                   [](float value) { return std::sqrt(value); });

    auto result = smoothed(runningMedian(level, medianFrames));

    // Never so sensitive that what leaks into an empty band looks loud.
    constexpr auto quietest = 0.01f;
    scaleToOne(result, std::max(quietest, valueAtShare(result, 0.99)));
    return result;
}

struct Peak
{
    int frame = 0;
    float height = 0.f;
};

std::vector<Peak> peaksOf(const Curve& curve)
{
    constexpr auto reach = 3;
    auto peaks = std::vector<Peak> {};
    auto size = static_cast<int>(curve.size());

    for (int i = 0; i < size; ++i)
    {
        auto from = curve.begin() + std::max(0, i - reach);
        auto to = curve.begin() + std::min(size, i + reach + 1);
        auto here = curve.begin() + i;

        if (*here > 0.f && std::max_element(from, to) == here)
            peaks.push_back({i, *here});
    }

    return peaks;
}

// What a strong hit measures.
float strongPeak(const std::vector<Peak>& peaks)
{
    constexpr auto faintest = 0.25f;
    auto heights = Curve {};

    for (const auto& peak: peaks)
        if (peak.height > faintest)
            heights.push_back(peak.height);

    return std::max(2.f * faintest, valueAtShare(std::move(heights), 0.9));
}

float meanAround(const std::vector<double>& sums, int frame)
{
    constexpr auto reach = 40;
    auto last = static_cast<int>(sums.size()) - 1;
    auto from = std::max(0, frame - reach);
    auto to = std::min(last, frame + reach + 1);
    return static_cast<float>((sums[static_cast<std::size_t>(to)]
                               - sums[static_cast<std::size_t>(from)])
                              / (to - from));
}

std::vector<Peak>
    pickOnsets(const Curve& curve, float strong, const BandSettings& settings)
{
    auto threshold = settings.threshold * strong;
    auto sums = std::vector<double> {0.0};

    for (auto value: curve)
        sums.push_back(sums.back() + value);

    auto picked = std::vector<Peak> {};
    auto spacing = static_cast<int>(settings.spacing * analysisRate);

    for (const auto& peak: peaksOf(curve))
    {
        if (peak.height < meanAround(sums, peak.frame) + threshold)
            continue;

        // Of two that are too close, the stronger stays.
        if (!picked.empty() && peak.frame - picked.back().frame < spacing)
        {
            if (peak.height > picked.back().height)
                picked.back() = peak;

            continue;
        }

        picked.push_back(peak);
    }

    return picked;
}

// A second order Butterworth filter.
class Filter
{
public:
    static Filter lowPass(double frequency, double sampleRate)
    {
        auto w = 2.0 * std::numbers::pi * std::min(frequency / sampleRate, 0.45);
        auto side = 0.5 * (1.0 - std::cos(w));
        return {w, side, 2.0 * side};
    }

    static Filter highPass(double frequency, double sampleRate)
    {
        auto w = 2.0 * std::numbers::pi * std::min(frequency / sampleRate, 0.45);
        auto side = 0.5 * (1.0 + std::cos(w));
        return {w, side, -2.0 * side};
    }

    float process(float input)
    {
        auto output = b0 * input + z1;
        z1 = b1 * input - a1 * output + z2;
        z2 = b0 * input - a2 * output;
        return output;
    }

private:
    Filter(double w, double sideGain, double middleGain)
    {
        auto alpha = std::sin(w) * std::numbers::sqrt2 / 2.0;
        auto scale = 1.0 / (1.0 + alpha);
        b0 = static_cast<float>(sideGain * scale);
        b1 = static_cast<float>(middleGain * scale);
        a1 = static_cast<float>(-2.0 * std::cos(w) * scale);
        a2 = static_cast<float>((1.0 - alpha) * scale);
    }

    float b0 = 0.f;
    float b1 = 0.f;
    float a1 = 0.f;
    float a2 = 0.f;
    float z1 = 0.f;
    float z2 = 0.f;
};

// The spectrum's window is several times longer than an attack. This finds the
// attack in the samples: where what follows is loudest against what came before.
class AttackFinder
{
public:
    AttackFinder(const Buffer& samplesToUse,
                 double sampleRateToUse,
                 const BandSettings& settings,
                 bool useSide)
        : samples(samplesToUse)
        , sampleRate(sampleRateToUse)
        , range(settings.attackRange)
        , span(toSamples(settings.attackSeconds))
        , rightSign(useSide ? -1.f : 1.f)
    {
    }

    double find(double roughTime)
    {
        auto from = toSamples(roughTime - searchBefore) - span;
        auto to = toSamples(roughTime + searchAfter) + span;
        sumLevels(from, to);

        auto best = span;
        auto bestRise = 0.0;

        for (int i = span; i + span < to - from; ++i)
        {
            auto here = sums[static_cast<std::size_t>(i)];
            auto before = here - sums[static_cast<std::size_t>(i - span)];
            auto after = sums[static_cast<std::size_t>(i + span)] - here;

            if (after - before > bestRise)
            {
                bestRise = after - before;
                best = i;
            }
        }

        return bestRise > 0.0 ? (from + best) / sampleRate : roughTime;
    }

private:
    static constexpr auto searchBefore = 0.015;
    static constexpr auto searchAfter = 0.03;
    static constexpr auto settling = 0.03;

    int toSamples(double seconds) const
    {
        return static_cast<int>(std::lround(seconds * sampleRate));
    }

    float sampleAt(int index) const
    {
        if (index < 0 || index >= samples.getNumSamples())
            return 0.f;

        auto right = std::min(1, samples.getNumChannels() - 1);
        return samples.getChannel(0)[index]
               + rightSign * samples.getChannel(right)[index];
    }

    void sumLevels(int from, int to)
    {
        auto highPass = Filter::highPass(range.low, sampleRate);
        auto lowPass = Filter::lowPass(range.high, sampleRate);

        for (int i = from - toSamples(settling); i < from; ++i)
            lowPass.process(highPass.process(sampleAt(i)));

        sums.assign(1, 0.0);

        for (int i = from; i < to; ++i)
            sums.push_back(
                sums.back()
                + std::abs(lowPass.process(highPass.process(sampleAt(i)))));
    }

    const Buffer& samples;
    double sampleRate = 0.0;
    Range range;
    int span = 0;
    float rightSign = 1.f;
    std::vector<double> sums;
};

// How well the onsets keep to a grid, as a vector: its length is 1 when all are
// on it, and its angle says where in the step they fall.
std::complex<double> gridFit(std::span<const SongOnset> onsets, double step)
{
    auto sum = std::complex<double> {};
    auto total = 1e-9;

    for (const auto& onset: onsets)
    {
        auto weight = static_cast<double>(onset.strength);
        sum += weight * std::polar(1.0, 2.0 * std::numbers::pi * onset.time / step);
        total += weight;
    }

    return sum / total;
}

struct StepFit
{
    double step = 0.0;
    double fit = 0.0;
};

StepFit bestStep(std::span<const SongOnset> onsets, Range steps, double resolution)
{
    auto best = StepFit {};

    for (auto step = steps.low; step <= steps.high; step += resolution)
        if (auto fit = std::abs(gridFit(onsets, step)); fit > best.fit)
            best = {step, fit};

    return best;
}

std::span<const SongOnset>
    onsetsWithin(const std::vector<SongOnset>& onsets, double from, double to)
{
    auto isBefore = [](const SongOnset& onset, double time)
    { return onset.time < time; };
    auto first = std::lower_bound(onsets.begin(), onsets.end(), from, isBefore);
    auto last = std::lower_bound(first, onsets.end(), to, isBefore);
    return {first, last};
}
} // namespace

SongMap::SongMap(const MakeASound::Files::LoadedAudio& audio)
{
    analyse(audio.audio, audio.sampleRate);
}

SongMap::SongMap(const MakeASound::FilePath& path)
{
    if (auto audio = MakeASound::Files::loadAudioFile(path))
        analyse(audio->audio, audio->sampleRate);
}

SongMap::SongMap(MakeASound::Span<const std::uint8_t> fileBytes)
{
    if (auto audio = MakeASound::Files::loadAudioFile(fileBytes))
        analyse(audio->audio, audio->sampleRate);
}

SongMap::SongMap(const Buffer& samples, double sampleRate)
{
    analyse(samples, sampleRate);
}

void SongMap::analyse(const Buffer& samples, double sampleRate)
{
    if (samples.isEmpty() || sampleRate <= 0.0)
        return;

    duration = samples.getNumSamples() / sampleRate;
    framesPerSecond = analysisRate;

    auto numFrames = static_cast<int>(duration * analysisRate) + 1;
    auto spectral =
        SpectralAnalysis {samples, sampleRate, sampleRate / analysisRate};
    auto rawBands = spectral.run(numFrames);

    for (auto i = std::size_t {0}; i < bands.size(); ++i)
    {
        const auto& settings = bandSettings[i];
        auto& raw = rawBands[i];
        auto& band = bands[i];
        band.energy = energyOf(raw.power, settings.medianFrames);
        auto strong = strongPeak(peaksOf(raw.rise));
        auto picked = pickOnsets(raw.rise, strong, settings);

        // Now that the onsets are known, they say what full strength is.
        auto full = std::max(strong, strongPeak(picked));
        band.onsetStrength = std::move(raw.rise);
        scaleToOne(band.onsetStrength, full);

        auto isWide = i == static_cast<std::size_t>(indexOf(SongBand::Wide));
        auto finder = AttackFinder {samples, sampleRate, settings, isWide};

        for (const auto& peak: picked)
        {
            // A rise lies between the frames it was measured from.
            auto rough = (peak.frame - 0.5 * riseFrames) / analysisRate;
            auto time = std::clamp(finder.find(rough), 0.0, duration);
            band.onsets.push_back({time, std::min(1.f, peak.height / full)});
        }

        std::sort(band.onsets.begin(),
                  band.onsets.end(),
                  [](const SongOnset& a, const SongOnset& b)
                  { return a.time < b.time; });
    }

    findGrid();
}

// Looks for one step that fits the whole track, then for the stretch of it where
// every few seconds agree on where the grid lies.
void SongMap::findGrid()
{
    const auto& all = onsets(SongBand::Full);
    constexpr auto fewestOnsets = std::size_t {16};

    if (all.size() < fewestOnsets)
        return;

    // Less than an octave, so that only one of a step and its double is there.
    constexpr auto steps = Range {0.11, 0.2};
    auto resolution = 0.2 * steps.low * steps.low / duration;
    auto coarse = bestStep(all, steps, resolution);
    auto fine = bestStep(all,
                         {coarse.step - resolution, coarse.step + resolution},
                         0.05 * resolution);

    constexpr auto trustedFit = 0.4;

    if (fine.fit < trustedFit)
        return;

    auto wholeFit = gridFit(all, fine.step);
    constexpr auto stretch = 5.0;
    auto found = Grid {.step = fine.step};

    for (auto from = 0.0; from < duration; from += stretch)
    {
        auto part = onsetsWithin(all, from, from + stretch);

        if (part.size() < 6)
            continue;

        auto partFit = gridFit(part, fine.step);
        auto apart = std::abs(std::arg(partFit * std::conj(wholeFit)));

        if (std::abs(partFit) < trustedFit || apart > 0.25 * std::numbers::pi)
            continue;

        if (found.end <= 0.0)
            found.start = from;

        found.end = std::min(duration, from + stretch);
    }

    if (found.end <= 0.0)
        return;

    auto within = onsetsWithin(all, found.start, found.end);
    auto phase = std::arg(gridFit(within, found.step)) / (2.0 * std::numbers::pi);
    found.origin = (phase - std::floor(phase)) * found.step;
    grid = found;
}

const SongMap::Band& SongMap::get(SongBand band) const
{
    return bands[static_cast<std::size_t>(indexOf(band))];
}

float SongMap::valueAt(const Curve& curve, double time) const
{
    if (!contains(time) || curve.empty())
        return 0.f;

    auto position = time * framesPerSecond;
    auto before = static_cast<std::size_t>(position);
    auto last = curve.size() - 1;
    auto share = static_cast<float>(position - std::floor(position));
    return std::lerp(
        curve[std::min(before, last)], curve[std::min(before + 1, last)], share);
}

float SongMap::energy(SongBand band, double time) const
{
    return valueAt(get(band).energy, time);
}

float SongMap::onsetStrength(SongBand band, double time) const
{
    return valueAt(get(band).onsetStrength, time);
}

const std::vector<SongOnset>& SongMap::onsets(SongBand band) const
{
    return get(band).onsets;
}

std::optional<SongOnset>
    SongMap::nextOnset(SongBand band, double time, float minimumStrength) const
{
    const auto& all = onsets(band);
    auto next = std::upper_bound(all.begin(),
                                 all.end(),
                                 time,
                                 [](double value, const SongOnset& onset)
                                 { return value < onset.time; });

    while (next != all.end() && next->strength < minimumStrength)
        ++next;

    if (next == all.end())
        return {};

    return *next;
}

std::optional<SongOnset>
    SongMap::previousOnset(SongBand band, double time, float minimumStrength) const
{
    const auto& all = onsets(band);
    auto next = std::upper_bound(all.begin(),
                                 all.end(),
                                 time,
                                 [](double value, const SongOnset& onset)
                                 { return value < onset.time; });

    while (next != all.begin())
        if (--next; next->strength >= minimumStrength)
            return *next;

    return {};
}

float SongMap::pulse(SongBand band, double time, double decaySeconds) const
{
    if (!contains(time) || decaySeconds <= 0.0)
        return 0.f;

    auto onset = previousOnset(band, time);

    if (!onset)
        return 0.f;

    auto left = std::max(0.0, 1.0 - (time - onset->time) / decaySeconds);
    return static_cast<float>(left * left);
}

float SongMap::activity(SongBand band, double time, double windowSeconds) const
{
    if (!contains(time) || windowSeconds <= 0.0)
        return 0.f;

    auto reach = 0.5 * windowSeconds;
    auto around = onsetsWithin(onsets(band), time - reach, time + reach);
    return static_cast<float>(static_cast<double>(around.size()) / windowSeconds);
}

std::optional<double> SongMap::sixteenthAt(double time) const
{
    if (grid.step <= 0.0 || time < grid.start || time >= grid.end)
        return {};

    return (time - grid.origin) / grid.step;
}

double SongMap::timeOfSixteenth(double position) const
{
    return grid.origin + position * grid.step;
}

const SongMap& theSong()
{
    static const auto song = []
    {
        auto bytes = EACPModels::bundledAssetBytes("track.wav");
        return bytes ? SongMap {*bytes} : SongMap {};
    }();

    return song;
}
} // namespace Avenger
