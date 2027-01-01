package io.github.exusxt.diaulosds;

import java.util.Arrays;
import java.util.List;

// The lower screen's own words, in the game's text language. Names and types come from the game itself.
final class Words {
    private static final List<String> CODES = Arrays.asList("en", "es", "fr", "de", "it", "pt", "jp", "ko");

    static final String[] SWITCH = { "Tap again to switch", "Toca otra vez para cambiar", "Toucher à nouveau pour changer",
        "Zum Wechseln erneut tippen", "Tocca di nuovo per cambiare", "Toque de novo para trocar", "もう一度タップして交代",
        "한 번 더 눌러 교체" };
    static final String[] SESSION = { "Session", "Sesión", "Session", "Sitzung", "Sessione", "Sessão", "プレイ時間", "플레이 시간" };
    static final String[] TEXT = { "Language", "Idioma", "Langue", "Sprache", "Lingua", "Idioma", "言語", "언어" };
    static final String[] LANGUAGE_ROM = { "Language ROM", "ROM de idioma", "ROM de langue", "Sprach-ROM", "ROM lingua",
        "ROM de idioma", "言語ROM", "언어 ROM" };
    static final String[] READY = { "Use this team?", "¿Usar este equipo?", "Utiliser cette équipe ?", "Dieses Team nehmen?",
        "Usare questa squadra?", "Usar esta equipe?", "このチームでいいですか？", "이 팀으로 할까요?" };
    static final String[] YES = { "OK", "OK", "OK", "OK", "OK", "OK", "OK", "OK" };
    static final String[] BACK = { "Back", "Atrás", "Retour", "Zurück", "Indietro", "Voltar", "もどる", "뒤로" };
    static final String[] LEVELS = { "The levels add up to too much", "Los niveles suman demasiado",
        "Le total des niveaux est trop élevé", "Die Level sind zusammen zu hoch", "La somma dei livelli è troppo alta",
        "A soma dos níveis é alta demais", "レベルの合計が高すぎます", "레벨 합계가 너무 높습니다" };

    static final String[] POWER = { "Power", "Potencia", "Puissance", "Stärke", "Potenza", "Poder", "威力", "위력" };
    static final String[] ACCURACY = { "Accuracy", "Precisión", "Précision", "Genauigkeit", "Precisione", "Precisão", "命中率",
        "명중률" };
    static final String[] EFFECT = { "Effect", "Eficacia", "Efficacité", "Wirkung", "Efficacia", "Eficácia", "効果", "효과" };
    // Attack, Defense, Speed, Special Attack, Special Defense, accuracy, evasion
    static final String[][] STATS = { { "ATK", "DEF", "SPE", "SPA", "SPD", "ACC", "EVA" },
        { "ATQ", "DEF", "VEL", "ATE", "DFE", "PRE", "EVA" }, { "ATT", "DÉF", "VIT", "ASP", "DSP", "PRÉ", "ESQ" },
        { "ANG", "VER", "INI", "SPA", "SPV", "GEN", "FLU" }, { "ATT", "DIF", "VEL", "ATS", "DFS", "PRE", "ELU" },
        { "ATQ", "DEF", "VEL", "ATE", "DFE", "PRE", "EVA" }, { "攻撃", "防御", "素早", "特攻", "特防", "命中", "回避" },
        { "공격", "방어", "스피드", "특공", "특방", "명중", "회피" } };

    // The Pokédex and the type chart
    static final String[] HOME = { "Home", "Inicio", "Accueil", "Übersicht", "Home", "Início", "ホーム", "홈" };
    static final String[] BATTLE = { "Battle", "Combate", "Combat", "Kampf", "Lotta", "Batalha", "バトル", "배틀" };
    // The controller's tab and the mini-games
    static final String[] PAD = { "Controls", "Controles", "Commandes", "Steuerung", "Comandi", "Controles", "操作", "조작" };
    static final String[] MINI_GAME = { "Mini-game", "Minijuego", "Mini-jeu", "Minispiel", "Minigioco", "Minijogo", "ミニゲーム", "미니게임" };
    static final String[] RECORD = { "Record", "Récord", "Record", "Rekord", "Record", "Recorde", "記録", "기록" };
    static final String[] NEW_RECORD = { "New record!", "¡Nuevo récord!", "Nouveau record !", "Neuer Rekord!", "Nuovo record!",
        "Novo recorde!", "新記録！", "신기록!" };
    static final String[] TIME = { "Time", "Tiempo", "Temps", "Zeit", "Tempo", "Tempo", "タイム", "시간" };
    static final String[] COINS = { "# coins win", "Gana quien reúna #", "# pièces pour gagner", "# Münzen gewinnen", "# monete per vincere",
        "# moedas para vencer", "コイン#枚で優勝", "코인 #개로 우승" };
    static final String[] TYPE_CHART = { "Type chart", "Tipos", "Types", "Typentabelle", "Tipi", "Tipos", "タイプ相性", "타입 상성" };
    static final String[] SEARCH = { "Name or number", "Nombre o número", "Nom ou numéro", "Name oder Nummer", "Nome o numero",
        "Nome ou número", "名前・番号", "이름 또는 번호" };
    static final String[] LIST = { "List", "Lista", "Liste", "Liste", "Lista", "Lista", "一覧", "목록" };
    static final String[] RESULTS = { "Results", "Resultados", "Résultats", "Treffer", "Risultati", "Resultados", "検索結果", "결과" };
    static final String[] NOTHING = { "No matches", "Sin resultados", "Aucun résultat", "Keine Treffer", "Nessun risultato",
        "Nenhum resultado", "該当なし", "결과 없음" };
    static final String[] FOLLOW = { "Follow VS", "Seguir VS", "Suivre VS", "VS folgen", "Segui VS", "Seguir VS", "相手を追跡", "상대 따라가기" };
    static final String[] ATTACK = { "Attack", "Ataque", "Attaque", "Angriff", "Attacco", "Ataque", "攻撃", "공격" };
    static final String[] DEFENSE = { "Defense", "Defensa", "Défense", "Abwehr", "Difesa", "Defesa", "防御", "방어" };
    static final String[] COMPARE = { "Compare", "Comparar", "Comparer", "Vergleichen", "Confronta", "Comparar", "比較", "비교" };
    static final String[] TOTAL = { "Total", "Total", "Total", "Summe", "Totale", "Total", "合計", "합계" };
    static final String[] HP = { "HP", "PS", "PV", "KP", "PS", "PS", "HP", "HP" };
    static final String[] TOOLS_TAB = { "Tools", "Herramientas", "Outils", "Werkzeuge", "Strumenti", "Ferramentas", "ツール", "도구" };
    // Five volumes, sound, mute, delay with its three lengths, export and its two answers
    static final String[][] TOOLS = {
        { "Master", "Music", "Effects", "Voices", "Game Boy", "Sound", "Mute in background", "Sound delay", "Short", "Normal",
            "Long", "Export diagnostics", "Diagnostics saved", "Export failed" },
        { "General", "Música", "Efectos", "Voces", "Game Boy", "Sonido", "Silenciar en segundo plano", "Retardo de sonido",
            "Corto", "Normal", "Largo", "Exportar diagnóstico", "Diagnóstico guardado", "Error al exportar" },
        { "Général", "Musique", "Effets", "Voix", "Game Boy", "Son", "Muet en arrière-plan", "Délai audio", "Court", "Normal",
            "Long", "Exporter le diagnostic", "Diagnostic enregistré", "Échec de l’export" },
        { "Gesamt", "Musik", "Effekte", "Stimmen", "Game Boy", "Ton", "Im Hintergrund stumm", "Tonverzögerung", "Kurz", "Normal",
            "Lang", "Diagnose exportieren", "Diagnose gespeichert", "Export fehlgeschlagen" },
        { "Generale", "Musica", "Effetti", "Voci", "Game Boy", "Audio", "Silenzia in background", "Ritardo audio", "Breve",
            "Normale", "Lungo", "Esporta diagnostica", "Diagnostica salvata", "Esportazione fallita" },
        { "Geral", "Música", "Efeitos", "Vozes", "Game Boy", "Som", "Mudo em segundo plano", "Atraso do som", "Curto", "Normal",
            "Longo", "Exportar diagnóstico", "Diagnóstico salvo", "Falha ao exportar" },
        { "全体", "音楽", "効果音", "ボイス", "ゲームボーイ", "音声", "バックグラウンドで消音", "音の遅延", "短い", "標準",
            "長い", "診断をエクスポート", "診断を保存しました", "保存できませんでした" },
        { "전체", "음악", "효과음", "음성", "게임보이", "소리", "백그라운드에서 음소거", "소리 지연", "짧게", "보통",
            "길게", "진단 내보내기", "진단을 저장했습니다", "내보내지 못했습니다" } };
    // The team helper: suggested, strong, weak, weak to, takes
    static final String[][] HELPER = { { "Suggested", "strong", "weak", "weak to", "takes" },
        { "Sugerencia", "fuerte", "débil", "débil a", "recibe" }, { "Conseil", "fort", "faible", "faible à", "subit" },
        { "Vorschlag", "stark", "schwach", "schwach gegen", "erhält" }, { "Consiglio", "forte", "debole", "debole a", "subisce" },
        { "Sugestão", "forte", "fraco", "fraco contra", "recebe" }, { "おすすめ", "有利", "不利", "弱点", "被ダメ" },
        { "추천", "유리", "불리", "약점", "받음" } };
    // Switch after a KO: the opponent's next Pokémon, the question, its answers
    static final String[] NEXT = { "Next:", "Siguiente:", "Suivant :", "Nächstes:", "Prossimo:", "Próximo:", "次：", "다음:" };
    static final String[] CHANGE_QUESTION = { "Switch Pokémon?", "¿Cambiar de Pokémon?", "Changer de Pokémon ?",
        "Pokémon wechseln?", "Cambiare Pokémon?", "Trocar de Pokémon?", "ポケモンを交代しますか？", "포켓몬을 교체할까요?" };
    static final String[] STAY = { "Stay in", "Seguir", "Continuer", "Weiterkämpfen", "Continua", "Continuar", "続ける", "계속 싸우기" };
    static final String[] CHANGE = { "Switch", "Cambiar", "Changer", "Wechseln", "Cambia", "Trocar", "交代", "교체" };
    // A move that cannot be chosen now, and a Pokémon that cannot come in because the one that is out is held
    static final String[] BLOCKED = { "disabled", "bloqueado", "bloquée", "blockiert", "bloccata", "bloqueado", "使えない", "사용 불가" };
    static final String[] HELD = { "can't switch", "sin cambio", "pas d’échange", "kein Wechsel", "niente cambio", "sem troca",
        "交代できない", "교체 불가" };
    // Why no move can be chosen, as DS_LOCK_* in panel.h: recharging, goes on, charged, holds on, Bide, held, Encore, no PP
    static final String[][] LOCKS = {
        { "Must recharge", "Keeps attacking", "Attack under way", "Holds the opponent", "Biding its time", "Held by the opponent",
            "Encore: that move is blocked", "No moves left" },
        { "Debe descansar", "Sigue atacando", "Ataque en curso", "Retiene al rival", "Espera su momento", "Atrapado por el rival",
            "Otra vez: movimiento bloqueado", "No quedan movimientos" },
        { "Doit se reposer", "Continue d’attaquer", "Attaque préparée", "Tient l’adversaire", "Patiente", "Pris au piège",
            "Encore : attaque bloquée", "Plus d’attaque disponible" },
        { "Muss sich erholen", "Greift weiter an", "Attacke läuft", "Hält den Gegner fest", "Wartet ab", "Wird festgehalten",
            "Zugabe: Attacke blockiert", "Keine Attacke mehr einsetzbar" },
        { "Deve riposare", "Continua ad attaccare", "Attacco in corso", "Trattiene il nemico", "Attende", "Intrappolato",
            "Ripeti: mossa bloccata", "Nessuna mossa disponibile" },
        { "Precisa descansar", "Continua atacando", "Ataque em andamento", "Segura o oponente", "Aguarda", "Preso pelo oponente",
            "Encore: golpe bloqueado", "Nenhum golpe disponível" },
        { "反動で動けない", "攻撃を続ける", "技の途中", "相手をしめつけている", "がまんしている", "しめつけられている",
            "アンコール：技が使えない", "出せる技がない" },
        { "반동으로 움직일 수 없다", "공격을 계속한다", "기술 준비 중", "상대를 조이고 있다", "참는 중", "붙잡혀 있다",
            "앙코르: 기술 사용 불가", "쓸 수 있는 기술이 없다" } };
    static final String[] GO_ON = { "Continue", "Continuar", "Continuer", "Weiter", "Continua", "Continuar", "続ける", "계속" };
    static final String[] STRUGGLE = { "Struggle", "Combate", "Lutte", "Verzweifler", "Scontro", "Struggle", "わるあがき", "발버둥" };
    // Why: low HP, asleep, frozen, raised stats, nothing better
    static final String[][] REASONS = { { "low HP", "asleep", "frozen", "stats raised", "no better switch" },
        { "pocos PS", "dormido", "congelado", "características subidas", "ningún cambio mejor" },
        { "PV faibles", "endormi", "gelé", "stats augmentées", "aucun meilleur choix" },
        { "wenig KP", "schläft", "eingefroren", "Statuswerte erhöht", "kein Wechsel ist besser" },
        { "pochi PS", "addormentato", "congelato", "statistiche aumentate", "nessun cambio migliore" },
        { "poucos PS", "dormindo", "congelado", "atributos aumentados", "nenhuma troca melhor" },
        { "HPが少ない", "ねむり", "こおり", "能力アップ中", "交代は不要" },
        { "HP 부족", "잠듦", "얼음", "능력치 상승", "더 나은 교체 없음" } };
    // Picking the six: 0 title, 1 suggestion, 2 party, 3 box, 4 rentals, 5 done, 6 of six, 7 own and rentals, 8 own only,
    // 9 rentals only, 10 another, 11 take, 12 trainer, 13 strong against, 14 even or weak against, 15 calculating,
    // 16 no team, 17 in the team, 18 total of three, 19 look above, 20 level total too high, 21 select, 22 back,
    // 23 register, 24 round 2, 25 empty box
    static final String[] PICK_TITLE = { "Team", "Equipo", "Équipe", "Teamwahl", "Squadra", "Equipe", "チーム選択", "팀 선택" };
    static final String[][] PICK = {
        { "Team", "Suggestion", "Party", "Box", "Rentals", "Done", "of 6 picked", "Own + rentals", "Own only", "Rentals only",
            "Another one", "Use this team", "Trainer", "strong", "close", "Calculating …",
            "Not enough Pokémon qualify.", "in team", "3 in battle: at most", "Choose on the upper screen.",
            "The level total is too high.", "Select", "Back", "Register", "Round 2", "No Pokémon qualify", "hard", "All", "Created" },
        { "Equipo", "Consejo", "Equipo GB", "Caja", "Alquiler", "Listo", "de 6 elegidos", "Propios + alquiler", "Solo propios",
            "Solo alquiler", "Otra propuesta", "Usar equipo", "Entrenador", "fuerte", "igualado", "Calculando …",
            "Faltan Pokémon permitidos.", "en equipo", "3 en combate: máx.", "Elige en la pantalla superior.",
            "La suma de niveles es demasiado alta.", "Elegir", "Atrás", "Registrar", "Ronda 2", "Ningún Pokémon permitido", "difícil", "Todos", "Creados" },
        { "Équipe", "Conseil", "Équipe GB", "Boîte", "Location", "Terminé", "sur 6 choisis", "Les miens + location",
            "Les miens", "Location", "Autre proposition", "Prendre l’équipe", "Dresseur", "fort", "serré",
            "Calcul en cours …", "Pas assez de Pokémon utilisables.", "choisi", "3 au combat : max.",
            "Choisissez sur l’écran du haut.", "Le total des niveaux dépasse la limite.", "Valider", "Retour", "Enregistrer",
            "Round 2", "Aucun Pokémon utilisable", "dur", "Tous", "Créés" },
        { "Teamwahl", "Vorschlag", "Team", "Box", "Leihen", "Fertig", "von 6 gewählt", "Eigene + Leihen", "Nur eigene",
            "Nur Leihen", "Anderer Vorschlag", "Team übernehmen", "Trainer", "stark", "knapp", "Wird berechnet …",
            "Zu wenige passende Pokémon.", "im Team", "3 im Kampf: höchstens", "Wähle auf dem oberen Bildschirm aus.",
            "Die Levelsumme ist zu hoch.", "Auswählen", "Zurück", "Registrieren", "Runde 2", "Keine passenden Pokémon", "schwer", "Alle", "Erzeugt" },
        { "Squadra", "Consiglio", "Squadra GB", "Box", "Noleggio", "Fatto", "di 6 scelti", "Propri + noleggio", "Solo propri",
            "Solo noleggio", "Altra proposta", "Usa squadra", "Allenatore", "forte", "alla pari",
            "Calcolo in corso …", "Pochi Pokémon ammessi.", "in squadra", "3 in lotta: max", "Scegli sullo schermo superiore.",
            "La somma dei livelli è troppo alta.", "Scegli", "Indietro", "Registra", "Round 2", "Nessun Pokémon ammesso", "dura", "Tutti", "Creati" },
        { "Equipe", "Sugestão", "Equipe GB", "Caixa", "Aluguel", "Pronto", "de 6 escolhidos", "Próprios + aluguel",
            "Só próprios", "Só aluguel", "Outra sugestão", "Usar esta equipe", "Treinador", "forte", "parelho",
            "Calculando …", "Faltam Pokémon permitidos.", "na equipe", "3 em batalha: máx.", "Escolha na tela superior.",
            "A soma dos níveis é alta demais.", "Escolher", "Voltar", "Registrar", "Rodada 2", "Nenhum Pokémon permitido", "difícil", "Todos", "Criados" },
        { "チーム選択", "おすすめ", "てもち", "ボックス", "レンタル", "決定", "/ 6 ひき", "自分 + レンタル", "自分のみ", "レンタルのみ",
            "別のおすすめ", "このチームにする", "トレーナー", "有利", "互角", "計算中 …", "使えるポケモンが足りません。", "選択済み",
            "3びきの合計レベル", "上の画面で選んでください。", "合計レベルが高すぎます。", "決定", "戻る", "登録", "ラウンド2",
            "使えるポケモンがいません", "不利", "すべて", "作成" },
        { "팀 선택", "추천", "지닌 포켓몬", "박스", "렌탈", "완료", "/ 6마리", "내 포켓몬 + 렌탈", "내 포켓몬만", "렌탈만", "다른 추천",
            "이 팀으로 하기", "트레이너", "유리", "비슷", "계산 중 …", "쓸 수 있는 포켓몬이 부족합니다.", "선택됨",
            "3마리 레벨 합계 최대", "위 화면에서 선택하세요.", "레벨 합계가 너무 높습니다.", "선택", "뒤로", "등록", "라운드 2",
            "쓸 수 있는 포켓몬이 없습니다", "불리", "모두", "만든 것" } };
    // By hu_type, as the lower screen numbers them
    static final String[][] TYPES = {
        { "Normal", "Fighting", "Flying", "Poison", "Ground", "Rock", "Bug", "Ghost", "Steel", "Fire", "Water", "Grass",
            "Electric", "Psychic", "Ice", "Dragon", "Dark", "Fairy" },
        { "Normal", "Lucha", "Volador", "Veneno", "Tierra", "Roca", "Bicho", "Fantasma", "Acero", "Fuego", "Agua", "Planta",
            "Eléctrico", "Psíquico", "Hielo", "Dragón", "Siniestro", "Hada" },
        { "Normal", "Combat", "Vol", "Poison", "Sol", "Roche", "Insecte", "Spectre", "Acier", "Feu", "Eau", "Plante",
            "Électrik", "Psy", "Glace", "Dragon", "Ténèbres", "Fée" },
        { "Normal", "Kampf", "Flug", "Gift", "Boden", "Gestein", "Käfer", "Geist", "Stahl", "Feuer", "Wasser", "Pflanze",
            "Elektro", "Psycho", "Eis", "Drache", "Unlicht", "Fee" },
        { "Normale", "Lotta", "Volante", "Veleno", "Terra", "Roccia", "Coleottero", "Spettro", "Acciaio", "Fuoco", "Acqua",
            "Erba", "Elettro", "Psico", "Ghiaccio", "Drago", "Buio", "Folletto" },
        { "Normal", "Lutador", "Voador", "Venenoso", "Terrestre", "Pedra", "Inseto", "Fantasma", "Aço", "Fogo", "Água",
            "Planta", "Elétrico", "Psíquico", "Gelo", "Dragão", "Sombrio", "Fada" },
        { "ノーマル", "かくとう", "ひこう", "どく", "じめん", "いわ", "むし", "ゴースト", "はがね", "ほのお", "みず", "くさ",
            "でんき", "エスパー", "こおり", "ドラゴン", "あく", "フェアリー" },
        { "노말", "격투", "비행", "독", "땅", "바위", "벌레", "고스트", "강철", "불꽃", "물", "풀",
            "전기", "에스퍼", "얼음", "드래곤", "악", "페어리" } };

    static int index(String code) { return Math.max(0, CODES.indexOf(code)); }

    static String languageName(int index) {
        return new String[] { "English", "Español", "Français", "Deutsch", "Italiano", "Português", "日本語", "한국어" }[index];
    }

    private Words() {}
}
