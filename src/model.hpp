#pragma once
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace pulse {
struct Reading {
    double temperature, humidity;
};

struct Result {
    double along, across;
    double score() const { return std::max(along, across); }
};

struct Model {
    Reading center, deviation;
    double correlation;

    Result predict(Reading point) const {
        const double x = (point.temperature - center.temperature) / deviation.temperature;
        const double y = (point.humidity - center.humidity) / deviation.humidity;
        // 标准化后的二维协方差矩阵对角线均为 1，特征向量可直接写出。
        const double signed_y = correlation < 0 ? -y : y;
        const double r = std::min(std::abs(correlation), 0.999);
        return {std::abs(x + signed_y) / std::sqrt(2 * (1 + r)),
                std::abs(x - signed_y) / std::sqrt(2 * (1 - r))};
    }
};

class Trainer {
public:
    void add(Reading p) {
        ++count_;
        const double dx = p.temperature - mean_.temperature;
        const double dy = p.humidity - mean_.humidity;
        mean_.temperature += dx / count_;
        mean_.humidity += dy / count_;
        xx_ += dx * (p.temperature - mean_.temperature);
        yy_ += dy * (p.humidity - mean_.humidity);
        xy_ += dx * (p.humidity - mean_.humidity);
    }

    Model fit() const {
        if (count_ < 10 || !(xx_ > 1e-10 && yy_ > 1e-10)) {
            throw std::runtime_error("Need at least 10 varying valid readings");
        }
        return {mean_, {std::sqrt(xx_ / (count_ - 1)), std::sqrt(yy_ / (count_ - 1))},
                std::clamp(xy_ / std::sqrt(xx_ * yy_), -1.0, 1.0)};
    }

private:
    int count_ = 0;
    Reading mean_{};
    double xx_ = 0, yy_ = 0, xy_ = 0;
};
}  // namespace pulse
