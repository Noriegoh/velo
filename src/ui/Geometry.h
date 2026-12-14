#pragma once

namespace velo::ui {

struct Rect {
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;

    [[nodiscard]] float right() const { return x + width; }
    [[nodiscard]] float bottom() const { return y + height; }
    bool operator==(const Rect&) const = default;

    [[nodiscard]] bool contains(float px, float py) const
    {
        return px >= x && px <= right() && py >= y && py <= bottom();
    }
};

struct Anchors {
    float minX = 0.5f;
    float minY = 0.5f;
    float maxX = 0.5f;
    float maxY = 0.5f;

    static Anchors point(float x, float y) { return {x, y, x, y}; }
    static Anchors stretch() { return {0.0f, 0.0f, 1.0f, 1.0f}; }
    static Anchors horizontalStretch(float y) { return {0.0f, y, 1.0f, y}; }
    static Anchors verticalStretch(float x) { return {x, 0.0f, x, 1.0f}; }
};

struct RectTransform {
    Anchors anchors;
    float pivotX = 0.5f;
    float pivotY = 0.5f;
    float sizeDeltaX = 0.0f;
    float sizeDeltaY = 0.0f;
    float anchoredPositionX = 0.0f;
    float anchoredPositionY = 0.0f;

    [[nodiscard]] Rect resolve(const Rect& parent) const
    {
        const float anchorReferenceX = parent.x + parent.width * (anchors.minX + anchors.maxX) * 0.5f;
        const float anchorReferenceY = parent.y + parent.height * (anchors.minY + anchors.maxY) * 0.5f;
        const float width = parent.width * (anchors.maxX - anchors.minX) + sizeDeltaX;
        const float height = parent.height * (anchors.maxY - anchors.minY) + sizeDeltaY;

        return {
            anchorReferenceX + anchoredPositionX - pivotX * width,
            anchorReferenceY + anchoredPositionY - pivotY * height,
            width,
            height,
        };
    }

    RectTransform& size(float width, float height)
    {
        sizeDeltaX = width;
        sizeDeltaY = height;
        return *this;
    }

    RectTransform& position(float x, float y)
    {
        anchoredPositionX = x;
        anchoredPositionY = y;
        return *this;
    }

    RectTransform& anchor(Anchors value)
    {
        anchors = value;
        return *this;
    }

    RectTransform& pivot(float x, float y)
    {
        pivotX = x;
        pivotY = y;
        return *this;
    }

    static RectTransform point(float anchorX, float anchorY, float width, float height)
    {
        RectTransform transform;
        transform.anchors = Anchors::point(anchorX, anchorY);
        transform.sizeDeltaX = width;
        transform.sizeDeltaY = height;
        return transform;
    }

    static RectTransform stretch(float left = 0.0f, float top = 0.0f, float right = 0.0f, float bottom = 0.0f)
    {
        RectTransform transform;
        transform.anchors = Anchors::stretch();
        transform.sizeDeltaX = -(left + right);
        transform.sizeDeltaY = -(top + bottom);
        transform.anchoredPositionX = 0.5f * (left - right);
        transform.anchoredPositionY = 0.5f * (top - bottom);
        return transform;
    }

    static RectTransform topStretch(float height, float inset = 0.0f)
    {
        RectTransform transform;
        transform.anchors = Anchors::horizontalStretch(0.0f);
        transform.sizeDeltaX = -2.0f * inset;
        transform.sizeDeltaY = height;
        transform.anchoredPositionY = inset + height * 0.5f;
        return transform;
    }

    static RectTransform bottomRight(float width, float height, float margin = 0.0f)
    {
        RectTransform transform;
        transform.anchors = Anchors::point(1.0f, 1.0f);
        transform.pivotX = 1.0f;
        transform.pivotY = 1.0f;
        transform.sizeDeltaX = width;
        transform.sizeDeltaY = height;
        transform.anchoredPositionX = -margin;
        transform.anchoredPositionY = -margin;
        return transform;
    }
};

} // namespace velo::ui
