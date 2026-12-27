#pragma once

#include <Geode/Geode.hpp>
#include <Geode/cocos/platform/CCImage.h>

namespace demonqueue {
    using namespace geode::prelude;
    using cocos2d::extension::CCScale9Sprite;

    inline CCScale9Sprite* resizeBar(
        CCScale9Sprite* bar,
        float width,
        float height
    ) {
        if (!bar)
            return nullptr;

        auto size = bar->getContentSize();

        if (size.height <= 0)
            return nullptr;

        float cap = size.height / 2.f;
        float scale = height / size.height;

        bar->setCapInsets({
            cap,
            1.f,
            size.width - cap * 2.f,
            size.height - 2.f
        });

        bar->setContentSize({
            width / scale,
            size.height
        });

        bar->setScale(scale);

        return bar;
    }

    inline CCScale9Sprite* makeMiniBar(
        float width,
        float height,
        ccColor3B color
    ) {
        auto bar = resizeBar(
            CCScale9Sprite::create(
                "GJ_progressBar_001.png"
            ),
            width,
            height
        );

        if (bar)
            bar->setColor(color);

        return bar;
    }

    inline CCSpriteFrame* makeGradientFrame() {
        CCImage image;

        if (!image.initWithImageFile(
            "GJ_progressBar_001.png"
        )) return nullptr;

        if (!image.hasAlpha())
            return nullptr;

        int width = image.getWidth();
        int height = image.getHeight();

        auto pixels = image.getData();

        if (!pixels || width <= 0 || height <= 1)
            return nullptr;

        for (int y = 0; y < height; y++) {
            float t = static_cast<float>(y)
                / (height - 1);

            int green = 237 - 64 * t;
            int blue = 255 - 36 * t;

            for (int x = 0; x < width; x++) {
                int i = (y * width + x) * 4;

                pixels[i] = 0;
                pixels[i + 1] =
                    pixels[i + 1] * green / 255;
                pixels[i + 2] =
                    pixels[i + 2] * blue / 255;

                // Preserve the original alpha channel.
            }
        }

        auto texture = new CCTexture2D();

        if (!texture->initWithImage(&image)) {
            texture->release();
            return nullptr;
        }

        texture->setAntiAliasTexParameters();

        auto size = texture->getContentSize();

        auto frame = CCSpriteFrame::createWithTexture(
            texture,
            {0.f, 0.f, size.width, size.height}
        );

        texture->release();

        return frame;
    }

    inline auto createQueueButtonSprite() {
        auto icon = CCSprite::create();
        icon->setContentSize({32.f, 32.f});

        auto gradient = makeGradientFrame();

        const float progress[] = {1.f, .65f, .32f};

        for (int i = 0; i < 3; i++) {
            float y = 25.f - i * 9.f;
            float fillWidth = 24.6f * progress[i];

            auto shadow = makeMiniBar(
                26.f, 6.2f, {0, 0, 0}
            );

            auto outline = makeMiniBar(
                26.f, 6.2f, {12, 16, 14}
            );

            auto track = makeMiniBar(
                24.6f, 4.8f, {32, 43, 34}
            );

            if (shadow) {
                shadow->setOpacity(55);
                shadow->setPosition({
                    16.3f, y - .65f
                });
                icon->addChild(shadow);
            }

            if (outline) {
                outline->setPosition({16.f, y});
                icon->addChild(outline);
            }

            if (track) {
                track->setPosition({16.f, y});
                icon->addChild(track);
            }

            auto fill = gradient
                ? resizeBar(
                    CCScale9Sprite::createWithSpriteFrame(
                        gradient
                    ),
                    fillWidth,
                    4.8f
                )
                : makeMiniBar(
                    fillWidth, 4.8f, {0, 229, 255}
                );

            if (fill) {
                fill->setPosition({
                    3.7f + fillWidth / 2.f, y
                });

                icon->addChild(fill);
            }
        }

        return CircleButtonSprite::create(icon);
    }
}
