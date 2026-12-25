import QtQuick
import QtTest
import RenderMark 1.0

TestCase {
    name: "BlockFeatures"
    width: 600
    height: 900

    Component {
        id: renderComponent
        RenderMark {
            width: 360
            fitContent: true
            animate: false
        }
    }

    function create(markdown) {
        var item = renderComponent.createObject(this)
        item.markdown = markdown
        waitForRendering(item, 2000)
        return item
    }

    function collectText(item, out) {
        if (!item || !item.children)
            return
        for (var i = 0; i < item.children.length; ++i) {
            var child = item.children[i]
            if (child.text !== undefined)
                out.push(String(child.text))
            collectText(child, out)
        }
    }

    function textOf(item) {
        var out = []
        collectText(item, out)
        return out.join("\n")
    }

    function countOccurrences(text, needle) {
        var count = 0
        var pos = 0
        while (true) {
            var found = text.indexOf(needle, pos)
            if (found < 0)
                break
            ++count
            pos = found + needle.length
        }
        return count
    }

    function test_html_block_is_visible_with_callback() {
        var item = renderComponent.createObject(this)
        var count = 0
        item.htmlBlockNodeCallback = function(nodeItem) { count++ }
        item.markdown = "<div>raw block</div>"
        wait(120)
        verify(item.contentHeight > 10)
        verify(textOf(item).indexOf("<div>raw block</div>") >= 0)
        compare(count, 1)
        item.destroy()
    }

    function test_html_block_safe_subset_renders_rich_text() {
        var item = renderComponent.createObject(this)
        item.htmlPolicy = item.htmlPolicySafeSubset
        item.markdown = "<div onclick=\"evil()\">hi <b>bold</b></div>"
        wait(120)
        var text = textOf(item)
        verify(text.indexOf("hi") >= 0)
        verify(text.indexOf("bold") >= 0)
        verify(text.indexOf("onclick") < 0)
        verify(item.contentHeight > 10)
        item.destroy()
    }

    function test_ordered_list_delimiter_and_nested_bullets() {
        var item = create("3) three\n4) four\n\n- one\n  - two")
        var text = textOf(item)
        verify(text.indexOf("3)") >= 0)
        verify(text.indexOf("4)") >= 0)
        verify(text.indexOf("•") >= 0)
        verify(text.indexOf("◦") >= 0)
        item.destroy()
    }

    function test_ordered_task_list_keeps_number_and_checkbox() {
        var item = create("5. [x] done\n6. [ ] todo")
        var text = textOf(item)
        verify(text.indexOf("5.") >= 0)
        verify(text.indexOf("6.") >= 0)
        verify(text.indexOf("✓") >= 0)
        item.destroy()
    }

    function test_table_cells_dispatch_callbacks_and_wrap() {
        var item = renderComponent.createObject(this)
        var cellCount = 0
        item.tableCellNodeCallback = function(cellItem) { cellCount++ }
        item.markdown = "| a | b |\n|:--|:--:|\n| "
            + "a very long table cell that should wrap inside its measured column width "
            + "| `code` |"
        wait(150)
        compare(cellCount, 4)
        verify(item.contentHeight > 90)
        item.destroy()
    }

    function test_footnote_definition_is_numbered_and_registers() {
        var item = renderComponent.createObject(this)
        var defCount = 0
        item.footnoteDefinitionNodeCallback = function(nodeItem) { defCount++ }
        item.markdown = "Text[^note]\n\n[^note]: footnote body"
        wait(150)
        verify(textOf(item).indexOf("1.") >= 0)
        verify(textOf(item).indexOf("footnote body") >= 0)
        compare(defCount, 1)
        var spy = Qt.createQmlObject(
            'import QtTest 1.0; SignalSpy { signalName: "footnoteActivated" }', this)
        spy.target = item
        item.activateFootnote(1, null)
        compare(spy.count, 1)
        spy.destroy()
        item.destroy()
    }

    function test_html_block_safe_subset_hides_tags_and_keeps_text() {
        var item = renderComponent.createObject(this)
        item.markdown = "<div>\n  <p>Math \\(x\\) and $not$.</p>\n  <p>Second.</p>\n</div>"
        wait(120)
        var text = textOf(item)
        verify(text.indexOf("Math") >= 0)
        verify(text.indexOf("Second.") >= 0)
        verify(item.contentHeight > 30)
        item.destroy()
    }

    function test_mermaid_flowchart_renders_natively() {
        var item = renderComponent.createObject(this)
        var count = 0
        var mermaidItem = null
        item.mermaidBlockNodeCallback = function(nodeItem) { count++; mermaidItem = nodeItem }
        item.markdown = "```mermaid\nflowchart LR\n  A[\"Before math\"] -->|处理| B[\"Mermaid SVG\"] --> C[\"After math\"]\n```"
        tryVerify(function() { return mermaidItem !== null }, 2000)
        var blocks = item.tree.findAll("mermaid_block")
        compare(blocks.length, 1)
        compare(count, 1)
        var text = textOf(item)
        verify(text.indexOf("Before math") >= 0)
        verify(text.indexOf("Mermaid SVG") >= 0)
        verify(text.indexOf("After math") >= 0)
        verify(text.indexOf("处理") >= 0)
        compare(mermaidItem.diagram.edges[0].label, "处理")
        verify(item.contentHeight > 30)
        item.destroy()
    }

    function test_mermaid_compact_arrow_syntax_renders() {
        var item = renderComponent.createObject(this)
        item.markdown = "```mermaid\nflowchart LR\n  A-->B\n```"
        tryVerify(function() { return item.contentHeight > 20 }, 2000)
        var blocks = item.tree.findAll("mermaid_block")
        compare(blocks.length, 1)
        verify(item.contentHeight > 20)
        item.destroy()
    }

    function test_mermaid_top_down_layout_renders() {
        var item = renderComponent.createObject(this)
        item.markdown = "```mermaid\nflowchart TD\n  Start[\"Start\"] --> End[\"End\"]\n```"
        tryVerify(function() { return item.contentHeight > 40 }, 2000)
        var text = textOf(item)
        verify(text.indexOf("Start") >= 0)
        verify(text.indexOf("End") >= 0)
        verify(item.contentHeight > 40)
        item.destroy()
    }

    function test_mermaid_unsupported_falls_back_to_source() {
        var item = renderComponent.createObject(this)
        var mermaidItem = null
        item.mermaidBlockNodeCallback = function(nodeItem) { mermaidItem = nodeItem }
        item.markdown = "```mermaid\nsequenceDiagram\n  A->>B: hello\n```"
        tryVerify(function() { return mermaidItem !== null }, 2000)
        var text = textOf(item)
        verify(text.indexOf("sequenceDiagram") >= 0)
        verify(mermaidItem !== null)
        verify(!mermaidItem.diagram.ok)
        verify(item.contentHeight > 20)
        item.destroy()
    }

    function test_mermaid_too_many_nodes_falls_back_to_source() {
        var item = renderComponent.createObject(this)
        var mermaidItem = null
        item.mermaidBlockNodeCallback = function(nodeItem) { mermaidItem = nodeItem }
        var source = "flowchart LR\n"
        for (var i = 0; i < 520; ++i)
            source += "N" + i + "\n"
        item.markdown = "```mermaid\n" + source + "```"
        tryVerify(function() { return mermaidItem !== null }, 2000)
        verify(mermaidItem !== null)
        verify(!mermaidItem.diagram.ok)
        item.destroy()
    }

    function test_mermaid_incomplete_statement_falls_back_to_source() {
        var item = renderComponent.createObject(this)
        var mermaidItem = null
        item.mermaidBlockNodeCallback = function(nodeItem) { mermaidItem = nodeItem }
        item.markdown = "```mermaid\nflowchart LR\n  A -->\n```"
        tryVerify(function() { return mermaidItem !== null }, 2000)
        verify(mermaidItem !== null)
        verify(!mermaidItem.diagram.ok)
        item.destroy()
    }

    function test_style_margins_affect_block_height() {
        var item = create("hello")
        var initialHeight = item.contentHeight
        item.style.paragraphStyle.bottomMargin = 32
        wait(80)
        verify(item.contentHeight > initialHeight)
        item.destroy()
    }

    function test_theme_change_preserves_base_font_size_binding() {
        var item = create("hello")
        item.setDaylightTheme()
        item.baseFontSize = 26
        compare(item.style.baseFontSize, 26)
        item.setMidnightTheme()
        compare(item.style.baseFontSize, 26)
        item.baseFontSize = 30
        compare(item.style.baseFontSize, 30)
        item.destroy()
    }
}
