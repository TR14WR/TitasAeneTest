package com.example.titasaene.ui.tutorial

import androidx.annotation.StringRes
import com.example.titasaene.R
import com.example.titasaene.ui.glossary.GlossaryHexView

object TutorialData {
    data class Slide(
        @param:StringRes val titleRes: Int,
        @param:StringRes val bodyRes: Int,
        val hex: HexEntry? = null
    )

    data class HexEntry(
        @param:StringRes val titleRes: Int,
        val kind: GlossaryHexView.Kind,
        @param:StringRes val descRes: Int
    )

    val slides = listOf(
        Slide(R.string.tutorial_slide1_title, R.string.tutorial_slide1_body),
        Slide(R.string.tutorial_slide2_title, R.string.tutorial_slide2_body,
            HexEntry(R.string.glossary_name_concrete, GlossaryHexView.Kind.TILE_CONCRETE, R.string.glossary_tile_concrete)),
        Slide(R.string.tutorial_slide3_title, R.string.tutorial_slide3_body,
            HexEntry(R.string.glossary_name_scout, GlossaryHexView.Kind.ENEMY_SCOUT, R.string.glossary_enemy_scout)),
        Slide(R.string.tutorial_slide4_title, R.string.tutorial_slide4_body,
            HexEntry(R.string.glossary_name_exit, GlossaryHexView.Kind.TILE_EXIT, R.string.glossary_tile_exit)),
        Slide(R.string.tutorial_slide5_title, R.string.tutorial_slide5_body,
            HexEntry(R.string.glossary_name_ice, GlossaryHexView.Kind.TILE_ICE, R.string.glossary_tile_ice)),
        Slide(R.string.tutorial_slide6_title, R.string.tutorial_slide6_body,
            HexEntry(R.string.glossary_name_grenade, GlossaryHexView.Kind.ITEM_GRENADE, R.string.glossary_item_grenade)),
        Slide(R.string.tutorial_slide7_title, R.string.tutorial_slide7_body),
        Slide(R.string.tutorial_slide8_title, R.string.tutorial_slide8_body),
    )

    @StringRes
    fun practiceHintRes(phase: Int) = when (phase) {
        0 -> R.string.tutorial_practice_0
        1 -> R.string.tutorial_practice_1
        2 -> R.string.tutorial_practice_2
        3 -> R.string.tutorial_practice_3
        4 -> R.string.tutorial_practice_4
        5 -> R.string.tutorial_practice_5
        else -> R.string.tutorial_practice_5
    }
}
