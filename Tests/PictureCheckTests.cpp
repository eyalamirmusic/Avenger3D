// The tests link the film's library and not the app, which is an executable.
#include "App/PictureCheck.cpp"

#include <NanoTest/NanoTest.h>

#include <vector>

using namespace nano;
using namespace Avenger;

namespace
{
Image filled(const eacp::Graphics::Color& colour)
{
    auto picture = Image {4, 3};

    for (int y = 0; y < 3; ++y)
        for (int x = 0; x < 4; ++x)
            picture.set(x, y, colour);

    return picture;
}

template <typename Failure>
bool throws(const std::function<void()>& call)
{
    try
    {
        call();
    }
    catch (const Failure&)
    {
        return true;
    }

    return false;
}

auto blankPictures = test("PictureCheck/blankIsAFailure") = []
{
    check(throws<RenderFailure>([] { requireDrawn({}); }));
    check(throws<RenderFailure>([] { requireDrawn(Image {4, 3}); }));
};

auto blackPictures = test("PictureCheck/blackFrameIsNotAFailure") = []
{
    auto black = filled({0.f, 0.f, 0.f, 1.f});
    check(!throws<RenderFailure>([&] { requireDrawn(black); }));
    check(isFlat(pixelsOf(black)));
};

auto flatPictures = test("PictureCheck/flatIsOneColour") = []
{
    auto grey = filled({0.5f, 0.5f, 0.5f, 1.f});
    check(isFlat(pixelsOf(grey)));

    // The last pixel counts too, and alpha does not.
    grey.set(3, 2, {0.5f, 0.5f, 0.5f, 0.25f});
    check(isFlat(pixelsOf(grey)));
    grey.set(3, 2, {0.5f, 0.5f, 0.6f, 1.f});
    check(!isFlat(pixelsOf(grey)));
};

auto drawsOnce = test("PictureCheck/goodPictureIsDrawnOnce") = []
{
    auto calls = std::vector<bool> {};
    auto draw = [&](bool again)
    {
        calls.push_back(again);
        return Image {4, 3};
    };

    check(drawTwice("a.png", draw).isValid());
    check(calls == std::vector<bool> {false});
};

auto drawsAgain = test("PictureCheck/failureIsDrawnAgain") = []
{
    auto calls = std::vector<bool> {};
    auto draw = [&](bool again)
    {
        calls.push_back(again);

        if (!again)
            throw RenderFailure("lost");

        return Image {4, 3};
    };

    check(drawTwice("a.png", draw).isValid());
    check(calls == std::vector<bool> {false, true});
};

auto givesUp = test("PictureCheck/secondFailureNamesThePicture") = []
{
    auto calls = 0;
    auto message = std::string {};

    try
    {
        drawTwice("a.png",
                  [&](bool) -> Image
                  {
                      ++calls;
                      throw RenderFailure("lost");
                  });
    }
    catch (const RenderFailure& failure)
    {
        message = failure.what();
    }

    check(calls == 2);
    check(message == "a.png was not written: lost");
};

auto otherErrors = test("PictureCheck/wrongRequestIsNotRepeated") = []
{
    auto calls = 0;
    auto draw = [&](bool) -> Image
    {
        ++calls;
        throw std::invalid_argument("no such take");
    };

    check(throws<std::invalid_argument>([&] { drawTwice("a.png", draw); }));
    check(calls == 1);
};
} // namespace
