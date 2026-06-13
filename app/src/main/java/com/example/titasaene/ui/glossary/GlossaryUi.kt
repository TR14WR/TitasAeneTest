package com.example.titasaene.ui.glossary

import android.content.Context
import android.view.Gravity
import android.widget.LinearLayout
import android.widget.TextView
import com.example.titasaene.R
import com.example.titasaene.data.GlossaryEntries

object GlossaryUi {
    enum class Section { GUIDE, TILES, ENEMIES, ITEMS, GODS }

    fun showSection(context: Context, content: LinearLayout, section: Section) {
        content.removeAllViews()
        when (section) {
            Section.GUIDE -> addText(context, content, context.getString(R.string.glossary_guide_body))
            Section.TILES -> GlossaryEntries.tiles.forEach { addRow(context, content, it) }
            Section.ENEMIES -> GlossaryEntries.enemies.forEach { addRow(context, content, it) }
            Section.ITEMS -> GlossaryEntries.items.forEach { addRow(context, content, it) }
            Section.GODS -> addText(context, content, context.getString(R.string.glossary_gods_body))
        }
    }

    fun addRow(context: Context, parent: LinearLayout, row: GlossaryEntries.Row) {
        val density = context.resources.displayMetrics.density
        val texts = LinearLayout(context).apply {
            orientation = LinearLayout.VERTICAL
            layoutParams = LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f)
        }
        texts.addView(TextView(context).apply {
            text = context.getString(row.titleRes)
            setTextColor(context.getColor(R.color.neon_cyan))
            textSize = 16f
        })
        texts.addView(TextView(context).apply {
            text = context.getString(row.descRes)
            setTextColor(context.getColor(R.color.text_main))
            textSize = 14f
        })
        val hex = GlossaryHexView(context).apply {
            kind = row.kind
            val size = (72 * density).toInt()
            layoutParams = LinearLayout.LayoutParams(size, size).apply {
                marginEnd = (12 * density).toInt()
            }
        }
        parent.addView(LinearLayout(context).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            addView(hex)
            addView(texts)
        }, LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.MATCH_PARENT,
            LinearLayout.LayoutParams.WRAP_CONTENT
        ).apply { bottomMargin = (10 * density).toInt() })
    }

    private fun addText(context: Context, parent: LinearLayout, text: String) {
        parent.addView(TextView(context).apply {
            this.text = text
            setTextColor(context.getColor(R.color.text_main))
            textSize = 15f
            setLineSpacing(4f, 1f)
        })
    }
}
