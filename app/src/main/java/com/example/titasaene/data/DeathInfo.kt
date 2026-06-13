package com.example.titasaene.data

import androidx.annotation.StringRes
import com.example.titasaene.R
import com.example.titasaene.ui.glossary.GlossaryHexView

object DeathInfo {
    data class Entry(
        @param:StringRes val nameRes: Int,
        @param:StringRes val descRes: Int,
        val hexKind: GlossaryHexView.Kind?
    )

    fun from(killerCode: Int): Entry = when (killerCode) {
        0 -> Entry(R.string.glossary_name_scout, R.string.glossary_enemy_scout, GlossaryHexView.Kind.ENEMY_SCOUT)
        1 -> Entry(R.string.glossary_name_lancer, R.string.glossary_enemy_lancer, GlossaryHexView.Kind.ENEMY_LANCER)
        2 -> Entry(R.string.glossary_name_shock, R.string.glossary_enemy_shock, GlossaryHexView.Kind.ENEMY_SHOCK)
        3 -> Entry(R.string.glossary_name_unknown, R.string.glossary_enemy_unknown, GlossaryHexView.Kind.ENEMY_UNKNOWN)
        4 -> Entry(R.string.glossary_name_turret, R.string.glossary_enemy_turret, GlossaryHexView.Kind.ENEMY_TURRET)
        10 -> Entry(R.string.death_killer_self, R.string.glossary_item_grenade, GlossaryHexView.Kind.ITEM_GRENADE)
        else -> Entry(R.string.death_killer_unknown, R.string.death_killer_unknown_desc, null)
    }
}
