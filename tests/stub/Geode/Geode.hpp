#pragma once
#include <string>
#include <string_view>

namespace geode {
    namespace log {
        template <class... Args>
        inline void info(std::string_view, Args&&...) {}
        inline void error(std::string_view) {}
    }
    namespace prelude { namespace log = ::geode::log; }
}

namespace cocos2d {
    struct CCPoint {
        float x = 0, y = 0;
        CCPoint() = default;
        CCPoint(float x_, float y_) : x(x_), y(y_) {}
    };
    class CCNode {
    public:
        virtual ~CCNode() = default;
        void setPosition(CCPoint) {}
        void setZOrder(int) {}
        void setScale(float) {}
        void setRotation(float) {}
    };
}
