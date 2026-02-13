#include "svg.h"

namespace svg {

    using namespace std::literals;

    namespace {

        void RenderColor(std::ostream& out, std::monostate) {
            out << "none"s;
        }

        void RenderColor(std::ostream& out, const std::string& value) {
            out << value;
        }

        void RenderColor(std::ostream& out, Rgb rgb) {
            out << "rgb("sv << static_cast<int>(rgb.red)
                << ',' << static_cast<int>(rgb.green)
                << ',' << static_cast<int>(rgb.blue) << ')';
        }

        void RenderColor(std::ostream& out, Rgba rgba) {
            out << "rgba("sv << static_cast<int>(rgba.red)
                << ',' << static_cast<int>(rgba.green)
                << ',' << static_cast<int>(rgba.blue)
                << ',' << rgba.opacity << ')';
        }

    }

    std::ostream &operator<<(std::ostream &os, const Color &color) {
        std::visit(
            [&os](const auto& value) {
                RenderColor(os, value);
            },
            color);
        return os;
    }

    std::ostream& operator<<(std::ostream &os, StrokeLineCap cap) {
        std::string_view sv;
        switch (cap) {
        case StrokeLineCap::BUTT:
            sv = "butt"sv;
            break;
        case StrokeLineCap::ROUND:
            sv = "round"sv;
            break;
        case StrokeLineCap::SQUARE:
            sv = "square"sv;
            break;
        }
        return os << sv;
    }

    std::ostream& operator<<(std::ostream& os, StrokeLineJoin join) {
        std::string_view sv;
        switch (join) {
        case StrokeLineJoin::ARCS:
            sv = "arcs"sv;
            break;
        case StrokeLineJoin::BEVEL:
            sv = "bevel"sv;
            break;
        case StrokeLineJoin::MITER:
            sv = "miter"sv;
            break;
        case StrokeLineJoin::MITER_CLIP:
            sv = "miter-clip"sv;
            break;
        case StrokeLineJoin::ROUND:
            sv = "round"sv;
            break;
        }
        return os << sv;
    }

    void Object::Render(const RenderContext& context) const {
        context.RenderIndent();

        // Делегируем вывод тега своим подклассам
        RenderObject(context);

        context.out << std::endl;
    }

    // ---------- Circle ------------------

    Circle& Circle::SetCenter(Point center) {
        center_ = center;
        return *this;
    }

    Circle& Circle::SetRadius(double radius) {
        radius_ = radius;
        return *this;
    }

    void Circle::RenderObject(const RenderContext& context) const {
        auto& out = context.out;
        out << "<circle cx=\""sv << center_.x << "\" cy=\""sv << center_.y << "\" "sv;
        out << "r=\""sv << radius_ << "\" "sv;
        RenderAttrs(out);
        out << "/>"sv;
    }

    // ---------- Polyline ------------------

    Polyline& Polyline::AddPoint(Point point) {
        points_.push_back(point);
        return *this;
    }

    void Polyline::RenderObject(const RenderContext& context) const {
        auto& out = context.out;
        out << "<polyline points=\"";

        bool first = true;
        for (const auto& point : points_) {
            if (!first) {
                out << " ";
            }
            out << point.x << "," << point.y;
            first = false;
        }

        out << "\"";
        RenderAttrs(out);
        out << " />";
    }

    // ---------- Text ------------------

    Text& Text::SetPosition(Point pos) {
        pos_ = pos;
        return *this;
    }

    Text& Text::SetOffset(Point offset) {
        offset_ = offset;
        return *this;
    }

    Text& Text::SetFontSize(uint32_t size) {
        size_ = size;
        return *this;
    }

    Text& Text::SetFontFamily(std::string font_family) {
        font_family_ = std::move(font_family);
        return *this;
    }

    Text& Text::SetFontWeight(std::string font_weight) {
        font_weight_ = std::move(font_weight);
        return *this;
    }

    Text& Text::SetData(std::string data) {
        data_ = std::move(data);
        return *this;
    }

    void Text::RenderObject(const RenderContext& context) const {
        using namespace std::literals;
        auto& out = context.out;

        out << "<text";
        RenderAttrs(out);
        out << " x=\"" << pos_.x << "\" y=\"" << pos_.y << "\"";
        out << " dx=\"" << offset_.x << "\" dy=\"" << offset_.y << "\"";
        out << " font-size=\"" << size_ << "\"";

        if (!font_family_.empty()) {
            out << " font-family=\"" << font_family_ << "\"";
        }
        if (!font_weight_.empty()) {
            out << " font-weight=\"" << font_weight_ << "\"";
        }

        out << ">";

        // Экранирование спецсимволов в тексте
        for (char c : data_) {
            switch (c) {
            case '\"': out << "&quot;"; break;
            case '\'': out << "&apos;"; break;
            case '<':  out << "&lt;";   break;
            case '>':  out << "&gt;";   break;
            case '&':  out << "&amp;";  break;
            default:   out << c;
            }
        }

        out << "</text>";
    }

    // ---------- Document ------------------

    void Document::AddPtr(std::unique_ptr<Object>&& obj) {
        objects_.emplace_back(std::move(obj));
    }

    void Document::Render(std::ostream& out) const {
        out << R"(<?xml version="1.0" encoding="UTF-8" ?>)" << '\n';
        out << R"(<svg xmlns="http://www.w3.org/2000/svg" version="1.1">)" << '\n';
        for (const auto& obj_ptr : objects_) {
            obj_ptr->Render({ out, 2 , 2});
        }
        out << R"(</svg>)" ;
    }

}  // namespace svg
