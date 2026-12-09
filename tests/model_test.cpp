#include "model.h"

#include <stdexcept>

#include <catch2/catch_test_macros.hpp>
#include <rawterm/core.h>
#include <rawterm/text.h>

#include "action.h"
#include "change.h"
#include "text_io.h"
#include "view.h"

TEST_CASE("Constructor", "[model]") {
    auto m = Model(32, "");

    REQUIRE(m.filename == "");
    REQUIRE(m.buf.capacity() == 32);
}

TEST_CASE("Constructor with params", "[model]") {
    lines_t expected_buf = {"foo", "bar", "baz"};
    auto m = Model(expected_buf, "", false);

    REQUIRE(m.filename == "");
    REQUIRE(m.buf.at(0) == "foo");
}

TEST_CASE("backspace", "[model]") {
    SECTION("backspace a newline") {
        lines_t v = {"foo", "bar", "baz"};
        auto m = Model(v, "", false);
        m.current_line = 1;
        std::ignore = m.backspace();

        REQUIRE(m.buf.size() == 2);
        REQUIRE(m.buf.at(0) == "foobar");
    }

    SECTION("backspace a char") {
        lines_t v = {"foo", "bar", "baz"};
        auto m = Model(v, "", false);
        m.current_line = 1;
        m.current_char = 2;
        std::ignore = m.backspace();

        REQUIRE(m.buf.size() == 3);
        REQUIRE(m.buf.at(1) == "br");
        REQUIRE(m.buf.at(1).size() == 2);
    }

    SECTION("backspace the last char") {
        lines_t v = {"foo", "bar", "baz"};
        auto m = Model(v, "", false);
        m.current_line = 1;
        m.current_char = 3;
        std::ignore = m.backspace();

        REQUIRE(m.buf.size() == 3);
        REQUIRE(m.buf.at(1) == "ba");
        REQUIRE(m.buf.at(1).size() == 2);
    }

    SECTION("backspace a tab-space") {
        lines_t v = {"    Some tab"};
        auto m = Model(v, "", false);
        m.current_char = 4;

        Redraw draw = m.backspace();
        REQUIRE(draw.type == RedrawType::Line);
        REQUIRE(draw.count == 4);

        REQUIRE(m.buf.at(0).size() == 8);
        REQUIRE(m.buf.at(0).at(0) == 'S');
    }
}

TEST_CASE("newline", "[model]") {
    SECTION("At end of line") {
        lines_t v = {"foo", "bar", "baz"};
        auto m = Model(v, "", false);

        m.current_char = 3;
        const std::size_t prev_line_len = m.newline();

        REQUIRE(prev_line_len == 3);
        REQUIRE(m.buf.size() == 4);
        REQUIRE(m.buf.at(0).size() == 3);
        REQUIRE(m.buf.at(1).size() == 1);
    }

    SECTION("At mid of line") {
        lines_t v = {"foo", "bar", "baz"};
        auto m = Model(v, "", false);

        m.current_char = 1;
        const std::size_t prev_line_len = m.newline();

        REQUIRE(prev_line_len == 1);
        REQUIRE(m.buf.size() == 4);
        REQUIRE(m.buf.at(0).size() == 1);
        REQUIRE(m.buf.at(0) == "f");
        REQUIRE(m.buf.at(1).size() == 2);
        REQUIRE(m.buf.at(1) == "oo");
    }

    SECTION("At start of line") {
        lines_t v = {"foo", "bar", "baz"};
        auto m = Model(v, "", false);

        const std::size_t prev_line_len = m.newline();

        REQUIRE(prev_line_len == 0);
        REQUIRE(m.buf.size() == 4);
        REQUIRE(m.buf.at(0).size() == 0);
        REQUIRE(m.buf.at(0) == "");
        REQUIRE(m.buf.at(1).size() == v.at(0).size());
        REQUIRE(m.buf.at(1) == "foo");
    }

    SECTION("Remove whitespace from second line") {
        lines_t v = {"Some long text", "and another"};
        auto m = Model(v, "", false);
        m.current_char = 4;

        const std::size_t prev_line_len = m.newline();
        REQUIRE(prev_line_len == 4);
        REQUIRE(m.buf.at(0) == "Some");
        REQUIRE(m.buf.at(1) == "long text");
        REQUIRE(m.buf.at(2) == "and another");
    }

    SECTION("Insert indentation") {
        lines_t v = {"    an indented line"};
        auto m = Model(v, "", false);
        m.current_char = 15;
        const std::size_t line_one_len = m.newline();

        REQUIRE(line_one_len == 11);
        REQUIRE(m.buf.at(0) == "    an indented");
        REQUIRE(m.buf.at(1) == "    line");
    }
}

TEST_CASE("insert", "[model]") {
    SECTION("Insert at start of line") {
        lines_t v = {"foo", "bar", "baz"};
        auto m = Model(v, "", false);

        m.insert('x');
        REQUIRE(m.buf.at(0) == "xfoo");
        REQUIRE(m.buf.at(0).size() == 4);
        REQUIRE(m.buf.size() == 3);

        m.insert('y');
        REQUIRE(m.buf.at(0) == "xyfoo");
        REQUIRE(m.buf.at(0).size() == 5);
        REQUIRE(m.buf.size() == 3);
    }

    SECTION("Insert in mid of line") {
        lines_t v = {"foo", "bar", "baz"};
        auto m = Model(v, "", false);

        m.current_char++;
        m.insert('x');

        REQUIRE(m.buf.at(0) == "fxoo");
        REQUIRE(m.buf.at(0).size() == 4);
        REQUIRE(m.buf.size() == 3);
    }

    SECTION("Insert at end of line") {
        lines_t v = {"foo", "bar", "baz"};
        auto m = Model(v, "", false);

        m.current_char = static_cast<unsigned int>(v.at(0).size());
        m.insert('x');

        REQUIRE(m.buf.at(0) == "foox");
        REQUIRE(m.buf.at(0).size() == 4);
        REQUIRE(m.buf.size() == 3);
    }
}

TEST_CASE("lineno_in_scope", "[model]") {
    lines_t v = {"foo", "bar", "baz"};
    auto m = Model(v, "", false);
    REQUIRE(m.lineno_in_scope(2));
    REQUIRE_FALSE(m.lineno_in_scope(6));
}

TEST_CASE("next_word_pos", "[model]") {
    auto m = Model({"This is the first line", "std::foo();"}, "", false);

    REQUIRE(m.next_word_pos().has_value());
    REQUIRE(m.next_word_pos().value() == 5);
    m.current_char = 19;
    REQUIRE_FALSE(m.next_word_pos().has_value());

    m.current_line++;
    m.current_char = 1;

    REQUIRE(m.next_word_pos().has_value());
    REQUIRE(m.next_word_pos().value() == 4);

    // if at end of line, don't crash
    m.current_line = 0;
    m.current_char = static_cast<uint>(m.buf.at(0).size()) - 1;
    REQUIRE_FALSE(m.next_word_pos().has_value());
}

TEST_CASE("prev_word_pos", "[model]") {
    auto m = Model({"This is the first line", "std::foo();"}, "", false);

    m.current_char = 21;
    REQUIRE(m.prev_word_pos().has_value());
    REQUIRE(m.prev_word_pos().value() == 5);

    m.current_char -= 5;
    REQUIRE(m.prev_word_pos().has_value());
    REQUIRE(m.prev_word_pos().value() == 6);

    m.current_char -= 6;
    REQUIRE(m.prev_word_pos().has_value());
    REQUIRE(m.prev_word_pos().value() == 4);

    // If at start of line, don't crash
    m.current_char = 0;
    REQUIRE_FALSE(m.prev_word_pos().has_value());
}

TEST_CASE("next_para_pos", "[model]") {
    auto m = Model({"line one", "line two", "line three", "", "line four", "line five"}, "", false);

    auto opt = m.next_para_pos();
    REQUIRE(opt.has_value());
    REQUIRE(opt.value() == 3);

    m.current_line = 4;

    opt = m.next_para_pos();
    REQUIRE(opt.has_value());
    REQUIRE(opt.value() == 1);

    m.current_line = 5;
    opt = m.next_para_pos();
    REQUIRE_FALSE(opt.has_value());
}

TEST_CASE("prev_para_pos", "[model]") {
    auto m = Model({"line one", "line two", "line three", "", "line four", "line five"}, "", false);

    auto opt = m.prev_para_pos();
    REQUIRE_FALSE(opt.has_value());

    m.current_line = static_cast<unsigned int>(m.buf.size() - 1);

    opt = m.prev_para_pos();
    REQUIRE(opt.has_value());
    REQUIRE(opt.value() == 2);

    m.current_line = 2;
    opt = m.prev_para_pos();
    REQUIRE(opt.has_value());
    REQUIRE(opt.value() == 2);
}

TEST_CASE("end_of_word_pos", "[model]") {
    auto m = Model({"line one", "", "line five"}, "", false);

    m.current_char = 7;
    REQUIRE(m.end_of_word_pos() == std::nullopt);

    m.current_char = 0;
    m.current_line = 1;
    REQUIRE(m.end_of_word_pos() == std::nullopt);

    m.current_line = 0;
    REQUIRE(m.end_of_word_pos().has_value());
    REQUIRE(m.end_of_word_pos().value() == 3);

    m.current_char = 3;
    REQUIRE(m.end_of_word_pos().has_value());
    REQUIRE(m.end_of_word_pos().value() == 4);
}

TEST_CASE("replace_char", "[model]") {
    auto m = Model({"line one", "", "line five"}, "", false);

    m.current_line = 1;
    m.replace_char('c');
    REQUIRE(m.buf.at(1).size() == 1);
    REQUIRE(m.buf.at(1) == "c");

    m.current_line = 2;
    m.current_char = 4;
    m.replace_char('_');
    REQUIRE(m.buf.at(2).size() == 9);
    REQUIRE(m.buf.at(2).at(4) == '_');
    REQUIRE(m.buf.at(2) == "line_five");
}

TEST_CASE("toggle_case", "[model]") {
    auto m = Model({"line one", "line two", "line three", "", "line four", "line five"}, "", false);

    m.toggle_case();
    REQUIRE(m.buf.at(0).at(0) == 'L');

    m.current_char = 4;
    REQUIRE(m.buf.at(0).at(4) == ' ');
}

TEST_CASE("find_next", "[model]") {
    auto m = Model({"line one", "line two", "line three", "", "line four", "line five"}, "", false);

    auto ret = m.find_next('o');
    REQUIRE(ret.has_value());
    REQUIRE(ret.value().vertical == 0);
    REQUIRE(ret.value().horizontal == 5);

    m.current_line += static_cast<unsigned int>(ret.value().vertical);
    m.current_char += static_cast<unsigned int>(ret.value().horizontal);

    ret = m.find_next('o');
    REQUIRE(ret.has_value());
    REQUIRE(ret.value().vertical == 1);
    REQUIRE(ret.value().horizontal == 7);

    m.current_line += static_cast<unsigned int>(ret.value().vertical);
    m.current_char += static_cast<unsigned int>(ret.value().horizontal);

    ret = m.find_next('_');
    REQUIRE_FALSE(ret.has_value());
}

TEST_CASE("find_prev", "[model]") {
    auto m = Model({"line one", "line two", "line three", "", "line four", "line five"}, "", false);
    m.current_line = 5;
    m.current_char = 8;

    auto ret = m.find_prev('f');
    REQUIRE(ret.has_value());
    REQUIRE(ret.value().vertical == 5);
    REQUIRE(ret.value().horizontal == 5);

    m.current_line = static_cast<unsigned int>(ret.value().vertical);
    m.current_char = static_cast<unsigned int>(ret.value().horizontal);
    REQUIRE(m.current_line == 5);
    REQUIRE(m.current_char == 5);
    REQUIRE(m.buf.at(5).at(5) == 'f');

    ret = m.find_prev('t');
    REQUIRE(ret.has_value());
    REQUIRE(ret.value().vertical == 2);
    REQUIRE(ret.value().horizontal == 5);

    m.current_line -= static_cast<unsigned int>(ret.value().vertical);
    m.current_char -= static_cast<unsigned int>(ret.value().horizontal);

    ret = m.find_prev('q');
    REQUIRE_FALSE(ret.has_value());
}

TEST_CASE("undo", "[model]") {
    auto m = Model({"line one", "line two", "line three", "", "line four", "line five"}, "", false);

    // NOTE: In the actual execution, wemove the cursor back one then perform
    // the same change as DelCurrentChar -- note that the current_char is one
    // less here. It _should_ be the `i` char that's deleted here.
    SECTION("Backspace") {
        m.current_line = 1;
        m.current_char = 1;
        m.undo_stack.push_back(Change(
            ActionType::Backspace, m.current_line, m.current_char + 1, m.get_current_char()));

        m.buf.at(m.current_line).erase(m.current_char, 1);
        REQUIRE(m.buf.at(m.current_line) == "lne two");

        REQUIRE(m.undo(24));
        REQUIRE(m.buf.at(m.current_line) == "line two");
    };

    SECTION("DelCurrentChar") {
        m.current_line = 1;
        m.current_char = 2;

        char next_char = m.buf.at(m.current_line).at(m.current_char);
        m.undo_stack.push_back(
            Change(ActionType::DelCurrentChar, m.current_line, m.current_char, next_char));
        m.buf.at(m.current_line).erase(m.current_char, 1);
        REQUIRE(m.buf.at(m.current_line) == "lie two");

        REQUIRE(m.undo(24));
        REQUIRE(m.buf.at(m.current_line) == "line two");
    };

    SECTION("Newline") {
        m.current_line = 1;
        m.current_char = 1;
        std::ignore = m.newline();
        REQUIRE(m.buf.at(m.current_line - 1) == "l");
        REQUIRE(m.buf.at(m.current_line) == "ine two");

        m.undo_stack.push_back(Change(ActionType::Newline, 1, 1));

        REQUIRE(m.undo(24));
        REQUIRE(m.buf.at(m.current_line - 1) == "line two");
        REQUIRE(m.buf.size() == 6);
    };

    SECTION("ToggleCase") {
        m.current_line = 1;
        m.current_char = 1;
        m.toggle_case();
        REQUIRE(m.get_current_char() == 'I');

        m.undo_stack.push_back(Change(ActionType::ToggleCase, m.current_line, m.current_char));
        REQUIRE(m.undo(24));
        REQUIRE(m.get_current_char() == 'i');
    };

    SECTION("InsertChar") {
        m.current_line = 1;
        m.current_char = 1;
        m.insert('?');
        REQUIRE(m.buf.at(m.current_line) == "l?ine two");

        m.undo_stack.push_back(Change(ActionType::InsertChar, m.current_line, m.current_char, '?'));
        REQUIRE(m.undo(24));
        REQUIRE(m.buf.at(m.current_line) == "line two");
    };

    SECTION("ReplaceChar") {
        m.current_line = 1;
        m.current_char = 1;

        m.undo_stack.push_back(
            Change(ActionType::ReplaceChar, m.current_line, m.current_char, m.get_current_char()));

        m.replace_char('?');
        REQUIRE(m.buf.at(m.current_line) == "l?ne two");

        REQUIRE(m.undo(24));
        REQUIRE(m.buf.at(m.current_line) == "line two");
    };

    SECTION("DelCurrentLine") {
        m.current_line = 1;
        m.undo_stack.push_back(Change(ActionType::DelCurrentLine, 1, 0, "line two"));

        m.delete_current_line();
        REQUIRE(m.buf.size() == 5);
        REQUIRE(m.buf.at(1) == "line three");

        REQUIRE(m.undo(24));
        REQUIRE(m.buf.size() == 6);
        REQUIRE(m.buf.at(1) == "line two");
    }

    SECTION("DelCurrentWord") {
        m.current_line = 1;
        m.current_char = 1;
        m.undo_stack.push_back(Change(ActionType::DelCurrentWord, 1, 0, "line"));

        const int delta = m.delete_current_word(m.current_word().value());
        REQUIRE(m.buf.at(1) == " two");
        REQUIRE(delta == 1);

        REQUIRE(m.undo(24));
        REQUIRE(m.buf.at(1) == "line two");
    }

    SECTION("IndentLine") {
        m.undo_stack.push_back(Change(ActionType::IndentLine, 0, 0));

        m.indent_curr_line();
        REQUIRE(m.buf.at(m.current_line).at(0) == ' ');
        REQUIRE(m.buf.at(m.current_line).at(1) == ' ');
        REQUIRE(m.buf.at(m.current_line).at(2) == ' ');
        REQUIRE(m.buf.at(m.current_line).at(3) == ' ');

        REQUIRE(m.undo(24));
        REQUIRE(m.buf.at(m.current_line).at(0) == 'l');
        REQUIRE(m.buf.at(m.current_line).at(1) == 'i');
        REQUIRE(m.buf.at(m.current_line).at(2) == 'n');
        REQUIRE(m.buf.at(m.current_line).at(3) == 'e');
    }

    SECTION("DedentLine") {
        m.indent_curr_line();
        REQUIRE(m.buf.at(m.current_line).at(0) == ' ');
        REQUIRE(m.buf.at(m.current_line).at(1) == ' ');
        REQUIRE(m.buf.at(m.current_line).at(2) == ' ');
        REQUIRE(m.buf.at(m.current_line).at(3) == ' ');

        m.undo_stack.push_back(Change(ActionType::DedentLine, 0, 0));
        m.dedent_curr_line();
        REQUIRE(m.buf.at(m.current_line).at(0) == 'l');
        REQUIRE(m.buf.at(m.current_line).at(1) == 'i');
        REQUIRE(m.buf.at(m.current_line).at(2) == 'n');
        REQUIRE(m.buf.at(m.current_line).at(3) == 'e');

        REQUIRE(m.undo(24));
        REQUIRE(m.buf.at(m.current_line).at(0) == ' ');
        REQUIRE(m.buf.at(m.current_line).at(1) == ' ');
        REQUIRE(m.buf.at(m.current_line).at(2) == ' ');
        REQUIRE(m.buf.at(m.current_line).at(3) == ' ');
    }
}

TEST_CASE("get_current_char", "[model]") {
    auto m = Model({"line one", "line two", "line three", "", "line four", "line five"}, "", false);
    REQUIRE(m.get_current_char() == 'l');

    m.current_line = 2;
    m.current_char = 4;
    REQUIRE(m.get_current_char() == ' ');
}

TEST_CASE("redo", "[model]") {
    auto m = Model({"line one", "line two", "line three", "", "line four", "line five"}, "", false);
    m.current_line = 1;
    m.current_char = 1;

    SECTION("Backspace") {
        m.insert('?');
        REQUIRE(m.buf.at(1) == "l?ine two");

        m.redo_stack.push(Change(ActionType::Backspace, m.current_line, m.current_char, 'i'));

        REQUIRE(m.redo(24));
        REQUIRE(m.buf.at(1) == "line two");
    };

    SECTION("DelCurrentChar") {
        m.redo_stack.push(Change(ActionType::DelCurrentChar, m.current_line, m.current_char, '?'));

        REQUIRE(m.redo(24));
        REQUIRE(m.buf.at(1) == "lne two");
    };

    SECTION("Newline") {
        m.redo_stack.push(Change(ActionType::Newline, m.current_line, m.current_char));

        REQUIRE(m.redo(24));
        REQUIRE(m.buf.at(m.current_line) == "l");
        REQUIRE(m.buf.at(m.current_line + 1) == "ine two");
    };

    SECTION("ToggleCase") {
        m.redo_stack.push(Change(ActionType::ToggleCase, m.current_line, m.current_char));
        REQUIRE(m.redo(24));
        REQUIRE(m.get_current_char() == 'I');
    };

    SECTION("InsertChar") {
        REQUIRE(m.buf.at(1) == "line two");

        m.redo_stack.push(Change(ActionType::InsertChar, m.current_line, m.current_char + 1, '?'));
        REQUIRE(m.redo(24));
        REQUIRE(m.buf.at(1) == "l?ine two");
    };

    SECTION("ReplaceChar") {
        m.replace_char('!');
        REQUIRE(m.buf.at(1) == "l!ne two");

        m.redo_stack.push(Change(ActionType::ReplaceChar, m.current_line, m.current_char, 'i'));

        REQUIRE(m.redo(24));
        REQUIRE(m.buf.at(1) == "line two");
    };

    SECTION("DelCurrentLine") {
        m.undo_stack.push_back(Change(ActionType::DelCurrentLine, 1, 0, "line two"));

        m.delete_current_line();
        REQUIRE(m.buf.size() == 5);
        REQUIRE(m.buf.at(1) == "line three");

        REQUIRE(m.undo(24));
        REQUIRE(m.buf.size() == 6);
        REQUIRE(m.buf.at(1) == "line two");

        REQUIRE(m.redo(24));
        REQUIRE(m.buf.size() == 5);
        REQUIRE(m.buf.at(1) == "line three");
    }

    SECTION("DelCurrentWord") {
        m.current_line = 1;
        m.current_char = 1;
        m.undo_stack.push_back(Change(ActionType::DelCurrentWord, 1, 0, "line"));

        const int delta = m.delete_current_word(m.current_word().value());
        REQUIRE(m.buf.at(1) == " two");
        REQUIRE(delta == 1);

        REQUIRE(m.undo(24));
        REQUIRE(m.buf.at(1) == "line two");

        REQUIRE(m.redo(24));
        REQUIRE(m.buf.at(1) == " two");
    }

    SECTION("IndentLine") {
        m.current_line = 0;
        m.current_char = 0;
        m.undo_stack.push_back(Change(ActionType::IndentLine, 0, 0));

        m.indent_curr_line();
        REQUIRE(m.buf.at(m.current_line).at(0) == ' ');
        REQUIRE(m.buf.at(m.current_line).at(1) == ' ');
        REQUIRE(m.buf.at(m.current_line).at(2) == ' ');
        REQUIRE(m.buf.at(m.current_line).at(3) == ' ');

        REQUIRE(m.undo(24));
        REQUIRE(m.buf.at(m.current_line).at(0) == 'l');
        REQUIRE(m.buf.at(m.current_line).at(1) == 'i');
        REQUIRE(m.buf.at(m.current_line).at(2) == 'n');
        REQUIRE(m.buf.at(m.current_line).at(3) == 'e');

        REQUIRE(m.redo(24));
        REQUIRE(m.buf.at(m.current_line).at(0) == ' ');
        REQUIRE(m.buf.at(m.current_line).at(1) == ' ');
        REQUIRE(m.buf.at(m.current_line).at(2) == ' ');
        REQUIRE(m.buf.at(m.current_line).at(3) == ' ');
    }

    SECTION("DedentLine") {
        m.current_line = 0;
        m.current_char = 0;
        m.indent_curr_line();
        REQUIRE(m.buf.at(m.current_line).at(0) == ' ');
        REQUIRE(m.buf.at(m.current_line).at(1) == ' ');
        REQUIRE(m.buf.at(m.current_line).at(2) == ' ');
        REQUIRE(m.buf.at(m.current_line).at(3) == ' ');

        m.undo_stack.push_back(Change(ActionType::DedentLine, 0, 0));
        m.dedent_curr_line();
        REQUIRE(m.buf.at(m.current_line).at(0) == 'l');
        REQUIRE(m.buf.at(m.current_line).at(1) == 'i');
        REQUIRE(m.buf.at(m.current_line).at(2) == 'n');
        REQUIRE(m.buf.at(m.current_line).at(3) == 'e');

        REQUIRE(m.undo(24));
        REQUIRE(m.buf.at(m.current_line).at(0) == ' ');
        REQUIRE(m.buf.at(m.current_line).at(1) == ' ');
        REQUIRE(m.buf.at(m.current_line).at(2) == ' ');
        REQUIRE(m.buf.at(m.current_line).at(3) == ' ');

        REQUIRE(m.redo(24));
        REQUIRE(m.buf.at(m.current_line).at(0) == 'l');
        REQUIRE(m.buf.at(m.current_line).at(1) == 'i');
        REQUIRE(m.buf.at(m.current_line).at(2) == 'n');
        REQUIRE(m.buf.at(m.current_line).at(3) == 'e');
    }
}

TEST_CASE("move_line_down", "[model]") {
    auto m = Model({"line one", "line two", "line three", "", "line four", "line five"}, "", false);

    REQUIRE(m.move_line_down());
    REQUIRE(m.buf.at(0) == "line two");
    REQUIRE(m.buf.at(1) == "line one");

    m.current_line++;

    REQUIRE(m.move_line_down());
    REQUIRE(m.buf.at(1) == "line three");
    REQUIRE(m.buf.at(2) == "line one");
}

TEST_CASE("move_line_up", "[model]") {
    auto m = Model({"line one", "line two", "line three", "", "line four", "line five"}, "", false);
    m.current_line = 5;

    REQUIRE(m.move_line_up());
    REQUIRE(m.buf.at(4) == "line five");
    REQUIRE(m.buf.at(5) == "line four");

    m.current_line--;

    REQUIRE(m.move_line_up());
    REQUIRE(m.buf.at(3) == "line five");
    REQUIRE(m.buf.at(4) == "");
}

TEST_CASE("set_read_only", "[model]") {
    auto m = Model(24, "");

    m.set_read_only("tests/fixture/read_only.txt");
    REQUIRE(m.readonly);

    m.set_read_only("tests/fixture/lorem_ipsum.txt");
    REQUIRE(!m.readonly);
}

TEST_CASE("delete_current_line", "[model]") {
    auto m = Model({"line one", "line two", "line three", "", "line four", "line five"}, "", false);
    m.delete_current_line();
    REQUIRE(m.buf.size() == 5);
    REQUIRE(m.buf.at(0) == "line two");
}

TEST_CASE("current_word", "[model]") {
    auto m = Model({"line one", "line two", "line three", "", "line four", "line five"}, "", false);

    SECTION("Middle of word") {
        m.current_line = 1;
        m.current_char = 2;

        const std::optional<WordPos> ret = m.current_word();
        REQUIRE(ret.has_value());
        REQUIRE(ret.value().text == "line");
        REQUIRE(ret.value().start_pos == 0);
    }

    SECTION("Search to end of line") {
        m.current_line = 1;
        m.current_char = 6;

        const std::optional<WordPos> ret = m.current_word();
        REQUIRE(ret.has_value());
        REQUIRE(m.buf.at(m.current_line).at(m.current_char) == 'w');
        REQUIRE(ret.value().text == "two");
        REQUIRE(ret.value().start_pos == 5);
    }
}

TEST_CASE("delete_current_word", "[model]") {
    auto m = Model({"line one", "line two", "line three", "", "line four", "line five"}, "", false);
    m.current_line = 1;
    m.current_char = 2;

    int delta = m.delete_current_word(m.current_word().value());
    REQUIRE(m.buf.at(1) == " two");
    REQUIRE(delta == 2);

    m.current_line = 2;
    m.current_char = 7;

    delta = m.delete_current_word(m.current_word().value());
    REQUIRE(m.buf.at(2) == "line ");
    REQUIRE(delta == 2);
}

TEST_CASE("search_text", "[model]") {
    auto m = Model(
        {"line one", "line two", "line three", "", "line four", "line five", "line six",
         "line seven", "line eight", "line nine", "line ten"},
        "", false);
    std::vector<std::string> ret = m.search_text("one");
    REQUIRE(ret.size() == 1);
    REQUIRE(rawterm::raw_str(ret.at(0)) == "|1| line one");
    REQUIRE(ret.at(0).contains("\x1b[7m"));
    REQUIRE(ret.at(0).contains("\x1b[0m"));

    ret = m.search_text("line");
    REQUIRE(ret.size() == 7);
    REQUIRE(rawterm::raw_str(ret.at(0)) == "|1| line one");
    REQUIRE(rawterm::raw_str(ret.at(6)) == "|8| line seven");
}

TEST_CASE("search_and_replace", "[model]") {
    auto m = Model(
        {"line one", "line two", "line three", "", "line four", "line five", "line six",
         "line seven", "line eight", "line nine", "line ten"},
        "", false);
    m.search_and_replace("one|TEST");
    REQUIRE(m.buf.at(0) == "line TEST");

    // multiline flag
    m.search_and_replace("line|entry|m");
    for (std::size_t i = 0; i < m.buf.size(); i++) {
        if (i == 3) { continue; }
        REQUIRE(m.buf.at(i).substr(0, 5) == "entry");
    }
}

TEST_CASE("find_next_str", "[model]") {
    auto m = Model(
        {"line one", "line two", "line three", "", "line four", "line five", "line six",
         "line seven", "line eight", "line nine", "line ten"},
        "", false);

    SECTION("Text not found") {
        REQUIRE(m.find_next_str(";f unknown") == std::nullopt);
        REQUIRE(m.search_str == "unknown");
    }

    SECTION("Test found in buf") {
        auto ret = m.find_next_str(";f line");
        REQUIRE(ret.has_value());
        REQUIRE(ret.value() == rawterm::Pos(1, 0));
        REQUIRE(m.search_str == "line");

        // Search str already set
        ret = m.find_next_str(";f");
        REQUIRE(ret.has_value());
        REQUIRE(ret.value() == rawterm::Pos(1, 0));
        REQUIRE(m.search_str == "line");
    }
}

TEST_CASE("indent_curr_line", "[model]") {
    auto m = Model({"foo", "bar"}, "", false);
    m.indent_curr_line();

    REQUIRE(m.buf.at(0).size() == 7);
    REQUIRE(m.buf.at(1).size() == 3);

    REQUIRE(m.buf.at(0).at(0) == ' ');
    REQUIRE(m.buf.at(0).at(4) == 'f');
}

TEST_CASE("dedent_curr_line", "[model]") {
    auto m = Model({"    foo", "bar"}, "", false);

    // Dedent a line that has some indentation
    m.dedent_curr_line();
    REQUIRE(m.buf.at(0).size() == 3);
    REQUIRE(m.buf.at(1).size() == 3);
    REQUIRE(m.buf.at(0).at(0) == 'f');

    // Dedent a line that has no indentation
    m.dedent_curr_line();
    REQUIRE(m.buf.at(0).size() == 3);
    REQUIRE(m.buf.at(1).size() == 3);
    REQUIRE(m.buf.at(0).at(0) == 'f');
}

TEST_CASE("add_mark", "[model]") {
    auto m = Model({"    foo", "bar"}, "", false);
    m.add_mark('a');

    REQUIRE(m.marks.size() == 1);
    REQUIRE(m.marks.at('a') == Mark(0, 0));
    REQUIRE_THROWS_AS(m.marks.at('b'), std::out_of_range);
}

TEST_CASE("is_marked", "[model]") {
    auto m = Model({"    foo", "bar"}, "", false);
    m.add_mark('a');

    REQUIRE(m.is_marked(0));
    REQUIRE(!m.is_marked(1));
}

TEST_CASE("go_to_mark", "[model]") {
    auto m = Model({"    foo", "bar"}, "", false);
    m.current_line = 1;
    m.current_char = 1;
    m.add_mark('a');
    REQUIRE(m.marks.size() == 1);

    m.current_line = 0;
    m.current_char = 0;

    REQUIRE(m.go_to_mark('a'));
    REQUIRE(m.current_line == 1);
    REQUIRE(m.current_char == 1);

    REQUIRE(!m.go_to_mark('b'));
}
