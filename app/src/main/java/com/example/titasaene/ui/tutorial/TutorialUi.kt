package com.example.titasaene.ui.tutorial

import android.content.Context
import android.widget.LinearLayout
import android.widget.TextView
import com.example.titasaene.R
import com.example.titasaene.ui.glossary.GlossaryUi

object TutorialUi {
    fun showSlide(context: Context, content: LinearLayout, slide: TutorialData.Slide) {
        content.removeAllViews()
        content.addView(TextView(context).apply {
            text = context.getString(slide.titleRes)
            setTextColor(context.getColor(R.color.neon_cyan))
            textSize = 20f
        })
        content.addView(TextView(context).apply {
            text = context.getString(slide.bodyRes)
            setTextColor(context.getColor(R.color.text_main))
            textSize = 15f
            setLineSpacing(4f, 1f)
            val d = context.resources.displayMetrics.density
            setPadding(0, (10 * d).toInt(), 0, 0)
        })
        slide.hex?.let { GlossaryUi.addRow(context, content, it.let {
            com.example.titasaene.data.GlossaryEntries.Row(it.titleRes, it.kind, it.descRes)
        }) }
    }
}
