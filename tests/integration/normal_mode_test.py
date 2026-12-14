from setup import setup
from setup import TmuxRunner


@setup("tests/fixture/test_file_1.txt")
def test_x_key(r: TmuxRunner):
    r.press("x")

    with open("tests/fixture/test_file_1.txt") as f:
        pre_text = f.readlines()[0].strip()

    assert r.lines()[0] == f" 1\u2502{pre_text[1:]}"


@setup("tests/fixture/test_file_1.txt")
def test_a_key(r: TmuxRunner):
    r.press("a")

    statusbar: list[str] = r.await_statusbar_parts()
    assert statusbar[0] == "WRITE"
    assert statusbar[-1] == "1:2"


@setup("tests/fixture/test_file_1.txt")
def test_upper_a_key(r: TmuxRunner):
    r.press("A")

    with open("tests/fixture/test_file_1.txt") as f:
        line_1_len: int = len(f.readlines()[0])

    statusbar: list[str] = r.await_statusbar_parts()
    assert statusbar[-1] == f"1:{line_1_len}"


@setup("tests/fixture/test_file_1.txt")
def test_underscore_key(r: TmuxRunner):
    r.type_str("llllllllj")
    statusbar: list[str] = r.await_statusbar_parts()
    assert statusbar[-1] == "2:9"

    r.press("_")
    statusbar = r.await_statusbar_parts()
    assert statusbar[-1] == "2:5"

    r.press("k")
    r.press("_")

    statusbar = r.await_statusbar_parts()
    assert statusbar[-1] == "1:1"


@setup("tests/fixture/test_file_1.txt")
def test_dollar_key(r: TmuxRunner):
    r.press("$")

    with open("tests/fixture/test_file_1.txt") as f:
        line_1_len: int = len(f.readlines()[0])

    statusbar: list[str] = r.await_statusbar_parts()
    assert statusbar[-1] == f"1:{line_1_len}"


@setup("tests/fixture/test_file_1.txt")
def test_w_key(r: TmuxRunner):
    r.press("w")
    statusbar: list[str] = r.await_statusbar_parts()
    assert statusbar[-1] == "1:6"

    r.press("w")
    statusbar = r.await_statusbar_parts()
    assert statusbar[-1] == "1:9"

    r.press("w")
    statusbar = r.await_statusbar_parts()
    assert statusbar[-1] == "1:14"

    # press again should not move
    r.press("w")
    statusbar = r.await_statusbar_parts()
    assert statusbar[-1] == "1:14"


@setup("tests/fixture/test_file_1.txt")
def test_b_key(r: TmuxRunner):
    # start at end of line
    r.press("$")

    with open("tests/fixture/test_file_1.txt") as f:
        line_1_len: int = len(f.readlines()[0])

    statusbar: list[str] = r.await_statusbar_parts()
    assert statusbar[-1] == f"1:{line_1_len}"

    r.press("b")
    statusbar = r.await_statusbar_parts()
    assert statusbar[-1] == "1:12"

    r.press("b")
    statusbar = r.await_statusbar_parts()
    assert statusbar[-1] == "1:7"

    r.press("b")
    statusbar = r.await_statusbar_parts()
    assert statusbar[-1] == "1:4"

    r.press("b")
    statusbar = r.await_statusbar_parts()
    assert statusbar[-1] == "1:1"

    # After reaching the start of the line, we don't crash
    r.press("b")
    statusbar = r.await_statusbar_parts()
    assert statusbar[-1] == "1:1"


@setup("tests/fixture/test_file_1.txt")
def test_upper_o_key(r: TmuxRunner):
    r.press("O")

    lines: list[str] = r.lines()
    assert lines[0] == " 1\u2502"
    assert lines[1] == " 2\u2502This is some text"

    statusbar: list[str] = r.await_statusbar_parts()
    assert statusbar[0] == "WRITE"
    assert statusbar[-1] == "1:1"


@setup("tests/fixture/test_file_1.txt")
def test_o_key(r: TmuxRunner):
    r.press("o")

    lines: list[str] = r.lines()
    assert lines[0] == " 1\u2502This is some text"
    assert lines[1] == " 2\u2502"

    statusbar: list[str] = r.await_statusbar_parts()
    assert statusbar[0] == "WRITE"
    assert statusbar[-1] == "2:1"


@setup("tests/fixture/lorem_ipsum.txt")
def test_open_squacket_key(r: TmuxRunner):
    r.type_str("j" * 14)
    r.press("[")

    statusbar: list[str] = r.await_statusbar_parts()
    assert statusbar[-1] == "9:1"

    r.press("[")
    statusbar = r.await_statusbar_parts()
    assert statusbar[-1] == "1:1"

    # Don't move when we're at the top line
    r.press("[")
    statusbar = r.await_statusbar_parts()
    assert statusbar[-1] == "1:1"


@setup("tests/fixture/lorem_ipsum.txt")
def test_close_squacket_key(r: TmuxRunner):
    r.type_str("j" * 14)
    r.press("]")

    r.assert_internal_cur_pos(19, 1)

    r.type_str("]" * 7)
    r.assert_internal_cur_pos(80, 1)

    # Go to end of file
    r.press("G")
    r.assert_internal_cur_pos(88, 1)

    r.press("]")
    r.assert_internal_cur_pos(88, 1)


@setup("tests/fixture/test_file_1.txt")
def test_r_key(r: TmuxRunner):
    r.press("r")
    r.press("#")

    assert r.lines()[0] == " 1\u2502#his is some text"

    # Empty line
    r.press("o")
    r.press("Escape")
    r.press("r")
    r.press("!")
    assert r.lines()[1] == " 2\u2502!"


@setup("tests/fixture/lorem_ipsum.txt")
def test_z_key(r: TmuxRunner):
    r.type_str("]" * 5)
    r.press("z")
    statusbar = r.await_statusbar_parts()
    assert statusbar[-1] == "48:1"
    r.await_cursor_pos(12, 4)


@setup("tests/fixture/lorem_ipsum.txt", multi_file=True)
def test_multi_file_z_key(r: TmuxRunner):
    r.type_str("]" * 5)
    r.press("z")
    r.assert_internal_cur_pos(48, 1)
    r.await_cursor_pos(13, 4)
    assert r.SELECTED_LINE_ANSI in r.color_screenshot()[13]


@setup("tests/fixture/lorem_ipsum.txt")
def test_upper_g_key(r: TmuxRunner):
    r.press("G")

    statusbar: list[str] = r.await_statusbar_parts()
    assert statusbar[-1] == "88:1"

    assert r.cursor_pos() == (21, 4)


@setup("tests/fixture/lorem_ipsum.txt")
def test_g_key(r: TmuxRunner):
    r.type_str("]]]]]")

    statusbar: list[str] = r.await_statusbar_parts()
    assert statusbar[-1] == "48:1"
    assert r.cursor_pos() == (18, 4)

    r.press("g")

    statusbar = r.await_statusbar_parts()
    assert statusbar[-1] == "1:1"
    assert r.cursor_pos() == (0, 4)


@setup("tests/fixture/test_file_1.txt")
def test_tilde_key(r: TmuxRunner):
    r.press("~")
    assert r.lines()[0][3] == "t"

    # Do nothing on a non-char character
    r.type_str("l" * 4)
    r.press("~")
    assert r.lines()[0][7] == " "


@setup("tests/fixture/test_file_1.txt")
def test_f_key(r: TmuxRunner):
    r.type_str("f ")
    statusbar: list[str] = r.await_statusbar_parts()
    assert statusbar[-1] == "1:5"

    # Search on next line
    r.type_str("fn")
    statusbar = r.await_statusbar_parts()
    assert statusbar[-1] == "2:15"


@setup("tests/fixture/test_file_1.txt")
def test_upper_f_key(r: TmuxRunner):
    r.type_str("j" * 2)
    r.press("$")
    statusbar: list[str] = r.await_statusbar_parts()
    assert statusbar[-1] == "3:20"

    r.type_str("Fw")
    statusbar = r.await_statusbar_parts()
    assert statusbar[-1] == "3:15"

    # Search backwards on prev line
    r.type_str("G_")
    r.type_str("Ft")
    statusbar = r.await_statusbar_parts()
    assert statusbar[-1] == "2:29"


@setup("tests/fixture/test_file_1.txt")
def test_undo_redo_backspace(r: TmuxRunner):
    r.type_str("l" * 6)
    r.press("i")
    r.press("BSpace")
    r.press("Escape")

    assert " is " not in r.lines()[0]

    r.press("u")
    assert r.lines()[0] == " 1\u2502This is some text"

    r.press("R")
    assert r.lines()[0] == " 1\u2502This s some text"


@setup("tests/fixture/test_file_1.txt")
def test_undo_redo_del_current_char(r: TmuxRunner):
    r.type_str("l" * 6)
    r.press("x")

    assert " is " not in r.lines()[0]

    r.press("u")
    assert r.lines()[0] == " 1\u2502This is some text"

    r.press("R")
    assert r.lines()[0] == " 1\u2502This i some text"


@setup("tests/fixture/test_file_1.txt")
def test_undo_redo_newline(r: TmuxRunner):
    r.type_str("l" * 7)
    r.press("i")
    r.press("Enter")
    r.press("Escape")

    assert r.await_statusbar_parts()[-1] == "2:1"
    lines: list[str] = r.lines()
    assert lines[0] == " 1\u2502This is"
    assert lines[1] == " 2\u2502some text"

    r.press("u")
    assert r.await_statusbar_parts()[-1] == "2:1"
    lines = r.lines()
    assert lines[0] == " 1\u2502This issome text"
    assert lines[1] == " 2\u2502    here is a newline and a tab"

    r.press("R")
    assert r.await_statusbar_parts()[-1] == "2:1"
    lines = r.lines()
    assert lines[0] == " 1\u2502This is"
    assert lines[1] == " 2\u2502some text"


@setup("tests/fixture/test_file_1.txt")
def test_undo_redo_toggle_case(r: TmuxRunner):
    r.press("l")
    r.press("~")

    line: str = r.lines()[0]
    assert "H" in line

    r.press("u")
    line = r.lines()[0]
    assert "H" not in line

    r.press("R")
    line = r.lines()[0]
    assert "H" in line


@setup("tests/fixture/test_file_1.txt")
def test_undo_redo_insert_char(r: TmuxRunner):
    r.type_str("ihello")
    r.press("Escape")

    line: str = r.lines()[0]
    assert line.startswith(" 1\u2502hello")

    r.press("u")
    line = r.lines()[0]
    assert line.startswith(" 1\u2502hellT")

    r.press("R")
    line = r.lines()[0]
    assert line.startswith(" 1\u2502hello")


@setup("tests/fixture/test_file_1.txt")
def test_undo_redo_replace_char(r: TmuxRunner):
    r.type_str("l" * 6)
    r.type_str("r!")

    line: str = r.lines()[0]
    assert " i! " in line

    r.press("u")
    line = r.lines()[0]
    assert " is " in line

    r.press("R")
    line = r.lines()[0]
    assert " i! " in line


@setup("tests/fixture/test_file_1.txt")
def test_undo_redo_delete_line(r: TmuxRunner):
    r.type_str("dl")
    assert "here is a newline" in r.lines()[0]
    r.press("u")
    assert "This is some text" in r.lines()[0]
    r.press("R")
    assert "here is a newline" in r.lines()[0]


@setup("tests/fixture/lorem_ipsum.txt")
def test_undo_redo_delete_word(r: TmuxRunner):
    # Position in middle of a word
    r.press("w")
    r.press("l")
    r.press("l")

    r.type_str("dw")  # delete word

    word: str = "Lorem ipsum"
    assert word not in r.lines()[0]

    # undo
    r.press("u")
    assert word in r.lines()[0]

    # redo
    r.press("R")
    assert word not in r.lines()[0]


@setup("tests/fixture/test_file_1.txt")
def test_undo_redo_indentline(r: TmuxRunner):
    r.press('>')
    assert r.lines()[0].startswith(" 1\u2502    ")

    # undo
    r.press("u")
    assert r.lines()[0].startswith(" 1\u2502This")

    # redo
    r.press("R")
    assert r.lines()[0].startswith(" 1\u2502    ")


@setup("tests/fixture/test_file_1.txt")
def test_undo_redo_dedentline(r: TmuxRunner):
    r.press('j')
    r.press('<')
    assert r.lines()[1].startswith(" 2\u2502here")

    # undo
    r.press("u")
    assert r.lines()[1].startswith(" 2\u2502    ")

    # redo
    r.press("R")
    assert r.lines()[1].startswith(" 2\u2502here")


@setup("tests/fixture/lorem_ipsum.txt")
def test_undo_redo_move_line_up(r: TmuxRunner):
    r.press("j")
    r.press("K")
    assert r.lines()[0].startswith("  1\u2502semper a")
    assert r.lines()[1].startswith("  2\u2502Lorem ipsum")

    # undo
    r.press("u")
    assert r.lines()[0].startswith("  1\u2502Lorem ipsum")
    assert r.lines()[1].startswith("  2\u2502semper a")

    # redo
    r.press("R")
    assert r.lines()[0].startswith("  1\u2502semper a")
    assert r.lines()[1].startswith("  2\u2502Lorem ipsum")


@setup("tests/fixture/lorem_ipsum.txt")
def test_undo_redo_move_line_down(r: TmuxRunner):
    r.press("J")
    assert r.lines()[0].startswith("  1\u2502semper a")
    assert r.lines()[1].startswith("  2\u2502Lorem ipsum")

    # undo
    r.press("u")
    assert r.lines()[0].startswith("  1\u2502Lorem ipsum")
    assert r.lines()[1].startswith("  2\u2502semper a")

    # redo
    r.press("R")
    assert r.lines()[0].startswith("  1\u2502semper a")
    assert r.lines()[1].startswith("  2\u2502Lorem ipsum")


@setup("tests/fixture/test_file_1.txt")
def test_upper_j_key(r: TmuxRunner):
    r.press("J")
    assert "here is a newline and a tab" in r.lines()[0]
    assert "This is some text" in r.lines()[1]


@setup("tests/fixture/test_file_1.txt")
def test_upper_k_key(r: TmuxRunner):
    r.press("G")
    r.press("K")
    assert "and another newline" in r.lines()[1]
    assert "here is a newline and a tab" in r.lines()[2]


@setup("tests/fixture/test_file_1.txt")
def test_upper_j_key_end_of_file(r: TmuxRunner):
    r.press("G")
    r.press("J")

    # Check nothing has changed
    # TODO: replace with r.MODIFIED_MARKER
    assert "[X]" not in r.statusbar_parts()
    assert len(r.statusbar_parts())


@setup("tests/fixture/test_file_1.txt")
def test_upper_k_key_start_of_file(r: TmuxRunner):
    r.press("K")

    # Check nothing has changed
    # TODO: replace with r.MODIFIED_MARKER
    assert "[X]" not in r.statusbar_parts()
    assert len(r.statusbar_parts())


@setup("tests/fixture/test_file_1.txt")
def test_tt_key(r: TmuxRunner):
    r.type_str("tt")

    tabs: list[str] = r.await_tab_bar_parts()
    assert len(tabs) == 2
    assert tabs[0] == "test_file_1.txt"
    r.assert_inverted_text(tabs[1], "NO NAME")

    r.await_cursor_pos(1, 3)


@setup("tests/fixture/test_file_1.txt")
def test_tn_key(r: TmuxRunner):
    r.type_str("tt")

    tabs: list[str] = r.await_tab_bar_parts()
    assert len(tabs) == 2
    assert tabs[0] == "test_file_1.txt"
    r.assert_inverted_text(tabs[1], "NO NAME")

    # wrap round
    r.type_str("tn")
    tabs = r.await_tab_bar_parts()
    r.assert_inverted_text(tabs[0], r.filename.split("/")[-1])
    assert tabs[1] == "NO NAME"

    r.assert_filename_in_statusbar("test_file_1.txt")

    # move right
    r.type_str("tn")
    tabs = r.await_tab_bar_parts()
    assert tabs[0] == r.filename.split("/")[-1]
    r.assert_inverted_text(tabs[1], "NO NAME")

    r.assert_filename_in_statusbar("NO NAME")


@setup("tests/fixture/test_file_1.txt")
def test_tp_key(r: TmuxRunner):
    r.type_str("tt")

    tabs: list[str] = r.await_tab_bar_parts()
    assert len(tabs) == 2
    assert tabs[0] == "test_file_1.txt"
    r.assert_inverted_text(tabs[1], "NO NAME")

    # move left
    r.type_str("tp")
    tabs = r.await_tab_bar_parts()
    r.assert_inverted_text(tabs[0], r.filename.split("/")[-1])
    assert tabs[1] == "NO NAME"

    r.assert_filename_in_statusbar("test_file_1.txt")

    # wrap around
    r.type_str("tp")
    tabs = r.await_tab_bar_parts()
    assert tabs[0] == r.filename.split("/")[-1]
    r.assert_inverted_text(tabs[1], "NO NAME")

    r.assert_filename_in_statusbar("NO NAME")


@setup("tests/fixture/test_file_1.txt")
def test_dl_key(r: TmuxRunner):
    assert "This is some text" in r.lines()[0]
    r.type_str("dl")
    assert "here is a newline" in r.lines()[0]


@setup("tests/fixture/test_file_1.txt")
def test_dl_end_of_file(r: TmuxRunner):
    r.type_str("jj")
    assert r.statusbar_parts()[-1] == "3:1"

    r.type_str("dl")
    assert r.statusbar_parts()[-1] == "2:1"

    assert r.lines()[2] == "~"


@setup("tests/fixture/test_file_1.txt")
def test_dw_key(r: TmuxRunner):
    r.press("w")
    r.press("l")
    r.press("l")

    r.type_str("dw")  # delete word

    assert "Lorem ipsum" not in r.lines()[0]


@setup("tests/fixture/test_file_1.txt")
def test_dw_key_end_of_file(r: TmuxRunner):
    r.type_str("Gwwel")
    r.type_str("dw")

    assert r.MODIFIED_MARKER not in r.statusbar_parts()
    assert "newline" in r.lines()[2]


@setup("tests/fixture/test_file_1.txt")
def test_e_key(r: TmuxRunner):
    assert r.statusbar_parts()[-1] == "1:1"

    r.press("e")
    assert r.statusbar_parts()[-1] == "1:4"

    r.press("e")
    assert r.statusbar_parts()[-1] == "1:7"


@setup("tests/fixture/test_file_1.txt")
def test_left_chevron_key(r: TmuxRunner):
    r.press('<')
    assert "[X]" not in r.statusbar_parts()

    r.press('j')
    r.press('<')
    assert "[X]" in r.statusbar_parts()
    assert "2\u2502here" in r.lines()[1]


@setup("tests/fixture/test_file_1.txt")
def test_right_chevron_key(r: TmuxRunner):
    r.press('>')
    assert "    This" in r.lines()[0]


@setup("tests/fixture/lorem_ipsum.txt")
def test_m_key(r: TmuxRunner):
    r.type_str("j" * 3)
    r.type_str("ma")
    r.press('j')

    target_line: str = r.color_screenshot()[3]
    assert "4\u2502" in target_line
    assert target_line.startswith("\x1b[38;2;95;250;104m")


@setup("tests/fixture/lorem_ipsum.txt")
def test_comma_key(r: TmuxRunner):
    r.type_str("j" * 3)
    r.type_str("ma")
    pos = r.cursor_pos()

    r.type_str("j" * 3)
    assert r.cursor_pos() != pos

    r.type_str("'a")
    assert r.cursor_pos() == pos

    target_line: str = r.color_screenshot()[3]
    assert "4\u2502" in target_line
    assert target_line.startswith(r.SELECTED_LINE_ANSI)
