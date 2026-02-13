#pragma once

#include <vector>
#include <optional>

#include "json.h"

namespace json {

    class Builder {
    private:
        class BaseContext;
        class KeyContext;
        class DictContext;
        class ArrayContext;

    public:
        KeyContext Key(std::string key);
        BaseContext Value(Node::Value value);
        DictContext StartDict();
        ArrayContext StartArray();
        Builder& EndDict();
        Builder& EndArray();
        Node Build();

    private:
        Node root_;
        std::vector<Node*> nodes_stack_;
        std::optional<std::string> current_key_;
        bool is_ready_ = false;

        class BaseContext {
        public:
            explicit BaseContext(Builder& builder) : builder_(builder) {}
            Node Build() {
                return builder_.Build();
            }
            KeyContext Key(std::string key) {
                return builder_.Key(std::move(key));
            }
            BaseContext Value(Node::Value value) {
                return builder_.Value(std::move(value));
            }
            DictContext StartDict() {
                return builder_.StartDict();
            }
            ArrayContext StartArray() {
                return builder_.StartArray();
            }
            Builder& EndDict() {
                return builder_.EndDict();
            }
            Builder& EndArray() {
                return builder_.EndArray();
            }

        private:
            Builder& builder_;
        };

        class DictContext : public BaseContext {
        public:
            DictContext(BaseContext base) : BaseContext(base) {}
            BaseContext Value(Node::Value value) = delete;
            DictContext StartDict() = delete;
            ArrayContext StartArray() = delete;
            BaseContext EndArray() = delete;
            Node Build() = delete;
        };

        class KeyContext : public BaseContext {
        public:
            KeyContext(BaseContext base) : BaseContext(base) {}
            DictContext Value(Node::Value value) {
                return BaseContext::Value(std::move(value));
            }
            Node Build() = delete;
            KeyContext Key(std::string key) = delete;
            BaseContext EndDict() = delete;
            BaseContext EndArray() = delete;
        };

        class ArrayContext : public BaseContext {
        public:
            ArrayContext(BaseContext base) : BaseContext(base) {}
            ArrayContext Value(Node::Value value) {
                return BaseContext::Value(std::move(value));
            }
            Node Build() = delete;
            KeyContext Key(std::string key) = delete;
            BaseContext EndDict() = delete;
        };
    };
}
