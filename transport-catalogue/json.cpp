#include "json.h"

#include <sstream>
#include <cctype>

using namespace std;

namespace json {

    namespace {

        Node LoadNode(istream& input);

        Node LoadArray(istream& input) {
            Array result;

            input >> ws;
            if (input.peek() == ']') {
                input.get();
                return Node(result);
            }

            while (true) {
                result.push_back(LoadNode(input));
                input >> ws;
                char next_char = input.peek();
                if (next_char == ',') {
                    input.get();
                } else if (next_char == ']') {
                    input.get();
                    break;
                } else {
                    throw ParsingError("Invalid character in array");
                }
            }

            return Node(result);
        }

        Node LoadNumber(istream& input) {
            string parsed_num;

            auto read_char = [&parsed_num, &input] {
                parsed_num += static_cast<char>(input.peek());
                input.get();
            };

            if (input.peek() == '-') {
                read_char();
            }
            while (isdigit(input.peek())) {
                read_char();
            }
            bool is_double = false;
            if (input.peek() == '.') {
                is_double = true;
                read_char();
                if (!isdigit(input.peek())) throw ParsingError("Digit expected after decimal point");
                while (isdigit(input.peek())) {
                    read_char();
                }
            }
            if (input.peek() == 'e' || input.peek() == 'E') {
                is_double = true;
                read_char();
                if (input.peek() == '+' || input.peek() == '-') {
                    read_char();
                }
                if (!isdigit(input.peek())) throw ParsingError("Digit expected in exponent");
                while (isdigit(input.peek())) {
                    read_char();
                }
            }

            try {
                if (is_double) {
                    return Node(stod(parsed_num));
                }
                try {
                    return Node(stoi(parsed_num));
                } catch(const std::out_of_range&) {
                    return Node(stod(parsed_num));
                }
            } catch (...) {
                throw ParsingError("Failed to convert "s + parsed_num + " to number"s);
            }
        }

        Node LoadString(istream& input) {
            string line;
            char c;
            while (input.get(c) && c != '"') {
                if (c == '\\') {
                    if (!input.get(c)) {
                        throw ParsingError("String parsing error");
                    }
                    switch (c) {
                    case 'n': line.push_back('\n'); break;
                    case 't': line.push_back('\t'); break;
                    case 'r': line.push_back('\r'); break;
                    case '"': line.push_back('"'); break;
                    case '\\': line.push_back('\\'); break;
                    default: throw ParsingError("Unrecognized escape sequence");
                    }
                } else {
                    line.push_back(c);
                }
            }
            if (input.fail()) {
                throw ParsingError("String parsing error");
            }
            return Node(line);
        }

        Node LoadDict(istream& input) {
            Dict result;

            input >> ws;
            if (input.peek() == '}') {
                input.get();
                return Node(result);
            }

            while(true) {
                input >> ws;
                if(input.peek() != '"') throw ParsingError("Dictionary key must be a string");
                input.get();
                string key = LoadString(input).AsString();

                input >> ws;
                if(input.get() != ':') throw ParsingError("':' is expected after a key in a dictionary");

                result.emplace(std::move(key), LoadNode(input));

                input >> ws;
                char next_char = input.peek();
                if (next_char == ',') {
                    input.get();
                } else if (next_char == '}') {
                    input.get();
                    break;
                } else {
                    throw ParsingError("Invalid character in dictionary");
                }
            }

            return Node(result);
        }

        Node LoadBool(std::istream& input) {
            string s(4, '\0');
            input.read(&s[0], 4);

            if (s == "true") {
                if (input.good() && isalpha(input.peek())) {
                    throw ParsingError("Invalid characters after true literal");
                }
                return Node(true);
            }
            if (s == "fals" && input.get() == 'e') {
                if (input.good() && isalpha(input.peek())) {
                    throw ParsingError("Invalid characters after false literal");
                }
                return Node(false);
            }
            throw ParsingError("Bool parsing error");
        }

        Node LoadNull(std::istream& input) {
            string s(4, '\0');
            input.read(&s[0], 4);
            if (s == "null") {
                if (input.good() && isalpha(input.peek())) {
                    throw ParsingError("Invalid characters after null literal");
                }
                return Node(nullptr);
            }
            throw ParsingError("Null parsing error");
        }

        Node LoadNode(istream& input) {
            char c;
            input >> ws;
            if(!input) {
                throw ParsingError("Unexpected EOF");
            }

            c = input.peek();

            if (c == '[') {
                input.get();
                return LoadArray(input);
            }
            if (c == '{') {
                input.get();
                return LoadDict(input);
            }
            if (c == '"') {
                input.get();
                return LoadString(input);
            }
            if (c == 't' || c == 'f') {
                return LoadBool(input);
            }
            if (c == 'n') {
                return LoadNull(input);
            }
            if (c == '-' || isdigit(c)) {
                return LoadNumber(input);
            }

            throw ParsingError("Unexpected character in LoadNode");
        }

    }  // namespace

    struct PrintContext {
        ostream& out;
        int indent_step = 4;
        int indent = 0;

        void PrintIndent() const {
            for (int i = 0; i < indent; ++i) {
                out.put(' ');
            }
        }

        PrintContext Indented() const {
            return {out, indent_step, indent + indent_step};
        }
    };

    void PrintNode(const Node& node, const PrintContext& ctx);

    void PrintValue(nullptr_t, const PrintContext& ctx) {
        ctx.out << "null";
    }

    void PrintValue(bool value, const PrintContext& ctx) {
        ctx.out << (value ? "true" : "false");
    }

    void PrintValue(const std::string& value, const PrintContext& ctx) {
        ctx.out << '"';
        for (const char c : value) {
            switch (c) {
            case '\r': ctx.out << "\\r"; break;
            case '\n': ctx.out << "\\n"; break;
            case '\t': ctx.out << "\\t"; break;
            case '"': ctx.out << "\\\""; break;
            case '\\': ctx.out << "\\\\"; break;
            default: ctx.out << c; break;
            }
        }
        ctx.out << '"';
    }

    void PrintValue(const Array& array, const PrintContext& ctx) {
        std::ostream& out = ctx.out;
        out << "[\n";
        bool first = true;
        auto inner_ctx = ctx.Indented();
        for (const Node& node : array) {
            if (first) {
                first = false;
            } else {
                out << ",\n";
            }
            inner_ctx.PrintIndent();
            PrintNode(node, inner_ctx);
        }
        out << '\n';
        ctx.PrintIndent();
        out << ']';
    }

    void PrintValue(const Dict& dict, const PrintContext& ctx) {
        std::ostream& out = ctx.out;
        out << "{\n";
        bool first = true;
        auto inner_ctx = ctx.Indented();
        for (const auto& [key, node] : dict) {
            if (first) {
                first = false;
            } else {
                out << ",\n";
            }
            inner_ctx.PrintIndent();
            PrintValue(key, inner_ctx);
            out << ": ";
            PrintNode(node, inner_ctx);
        }
        out << '\n';
        ctx.PrintIndent();
        out << '}';
    }

    template <typename T>
    void PrintValue(const T& value, const PrintContext& ctx) {
        ctx.out << value;
    }

    void PrintNode(const Node& node, const PrintContext& ctx) {
        visit([&ctx](const auto& value) { PrintValue(value, ctx); }, node.GetValue());
    }

    bool Node::IsInt() const {
        return std::holds_alternative<int>(*this);
    }

    bool Node::IsDouble() const {
        return IsInt() || std::holds_alternative<double>(*this);
    }

    bool Node::IsPureDouble() const {
        return std::holds_alternative<double>(*this);
    }

    bool Node::IsBool() const {
        return std::holds_alternative<bool>(*this);
    }

    bool Node::IsString() const {
        return std::holds_alternative<std::string>(*this);
    }

    bool Node::IsNull() const {
        return std::holds_alternative<std::nullptr_t>(*this);
    }

    bool Node::IsArray() const {
        return std::holds_alternative<Array>(*this);
    }

    bool Node::IsMap() const {
        return std::holds_alternative<Dict>(*this);
    }

    int Node::AsInt() const {
        if (!IsInt()) {
            throw std::logic_error("Not an int");
        }
        return std::get<int>(*this);
    }

    bool Node::AsBool() const {
        if (!IsBool()) {
            throw std::logic_error("Not a bool");
        }
        return std::get<bool>(*this);
    }

    double Node::AsDouble() const {
        if (!IsDouble()) {
            throw std::logic_error("Not a double");
        }
        return IsPureDouble() ? std::get<double>(*this) : static_cast<double>(AsInt());
    }

    const string& Node::AsString() const {
        if (!IsString()) {
            throw std::logic_error("Not a string");
        }
        return std::get<std::string>(*this);
    }

    const Array& Node::AsArray() const {
        if (!IsArray()) {
            throw std::logic_error("Not an array");
        }
        return std::get<Array>(*this);
    }

    const Dict& Node::AsMap() const {
        if (!IsMap()) {
            throw std::logic_error("Not a map");
        }
        return std::get<Dict>(*this);
    }

    const Node::Value &Node::GetValue() const {
        return *this;
    }

    bool Node::operator==(const Node &rhs) const {
        return GetValue() == rhs.GetValue();
    }

    bool Node::operator!=(const Node &rhs) const {
        return !(*this == rhs);
    }

    Document::Document(Node root)
        : root_(std::move(root)) {
    }

    const Node& Document::GetRoot() const {
        return root_;
    }

    bool Document::operator==(const Document& rhs) const {
        return root_ == rhs.root_;
    }

    bool Document::operator!=(const Document& rhs) const {
        return !(*this == rhs);
    }

    Document Load(istream& input) {
        stringstream sstr;
        sstr << input.rdbuf();
        return Document{LoadNode(sstr)};
    }

    bool operator==(const Document &lhs, const Document &rhs) {
        return lhs.GetRoot() == rhs.GetRoot();
    }

    void Print(const Document& doc, std::ostream& output) {
        PrintNode(doc.GetRoot(), PrintContext{output});
    }

}  // namespace json
