package com.example.titasaene.ui.glossary

import android.os.Bundle
import android.view.View
import android.widget.LinearLayout
import androidx.appcompat.app.AppCompatActivity
import com.example.titasaene.R

class GlossaryActivity : AppCompatActivity() {
    private lateinit var content: LinearLayout

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_glossary)
        content = findViewById(R.id.glossary_content)

        findViewById<View>(R.id.btn_glossary_back).setOnClickListener { finish() }
        findViewById<View>(R.id.btn_tab_guide).setOnClickListener {
            GlossaryUi.showSection(this, content, GlossaryUi.Section.GUIDE)
        }
        findViewById<View>(R.id.btn_tab_tiles).setOnClickListener {
            GlossaryUi.showSection(this, content, GlossaryUi.Section.TILES)
        }
        findViewById<View>(R.id.btn_tab_enemies).setOnClickListener {
            GlossaryUi.showSection(this, content, GlossaryUi.Section.ENEMIES)
        }
        findViewById<View>(R.id.btn_tab_items).setOnClickListener {
            GlossaryUi.showSection(this, content, GlossaryUi.Section.ITEMS)
        }
        findViewById<View>(R.id.btn_tab_gods).setOnClickListener {
            GlossaryUi.showSection(this, content, GlossaryUi.Section.GODS)
        }
        GlossaryUi.showSection(this, content, GlossaryUi.Section.GUIDE)
    }
}
