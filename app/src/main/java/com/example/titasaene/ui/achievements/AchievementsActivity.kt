package com.example.titasaene.ui.achievements

import android.os.Bundle
import android.view.View
import androidx.appcompat.app.AppCompatActivity
import com.example.titasaene.R

class AchievementsActivity : AppCompatActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_achievements)
        findViewById<View>(R.id.btnBack).setOnClickListener { finish() }
    }
}
