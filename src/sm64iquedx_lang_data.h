// 自动生成，请勿手工编辑。
#pragma once

struct Sm64IqueDxLangEntry { const char *key; const char *value; };

static const struct Sm64IqueDxLangEntry sLang_Chinese[] = {
    { "TITLE", "SM64IQUEDX" },
    { "MENU_ENTRY", "sm64iquedx 设置" },
    { "FONT", "中文字库（神游）" },
    { "FONT_DESC", "启用来自神游的中文字库，让对话、关卡名等 SM64 原生文本可渲染中文\n\n神游的中文字库仅 1072 字，在游玩汉化版 Rom-Hack 时容易出现缺字现象\n\nDynOS 高清纹理的字库支持需要打开该项才会使用" },
    { "DJUI_FONT", "中文字库（DJUI）" },
    { "DJUI_FONT_DESC", "启用来自 sm64coopdx 汉化版的 Unifont 字库，让对话、关卡名等 SM64 原生文本可渲染中文\n\n汉化版的中文字库支持 6791 字符，在游玩汉化版 Rom-Hack 时不易出现缺字现象\n\n此功能可在无神游 Rom 下使用" },
    { "DJUI_MODERN_FONT", "文本字库（djui_modern）" },
    { "DJUI_MODERN_FONT_DESC", "启用来自 djui_modern 的矢量字体字库，让对话、关卡名等 SM64 原生文本可渲染中文和日文（支持27961字形，为保证排版不变不替换非全角字符。默认字体是文渊圆体，你可以在字体目录放置“_iquedx”为后缀的字体文件进行替换。由于和英文字符差距过大可能会产生违和感，可以使用替换原版字符的DynOS包来缓解，如自带的 SM64-Reloaded-HUD）" },
    { "TEXT", "中文文本（神游）" },
    { "TEXT_DESC", "启用来自神游的中文文本（如对话文本、暂停菜单文本等），需与任意中文字库搭配使用" },
    { "TEXTURES", "中文纹理（神游）" },
    { "TEXTURES_DESC", "启用来自神游的中文纹理（如“能量”图标）" },
    { "TITLES", "彩色中文标题（神游）" },
    { "TITLES_DESC", "启用来自神游的彩色中文标题（包括 124 字的彩色字库和文本资源，如“暂停”“最高积分”等）" },
};

static const struct Sm64IqueDxLangEntry sLang_Czech[] = {
    { "TITLE", "SM64IQUEDX" },
    { "MENU_ENTRY", "Nastavení sm64iquedx" },
    { "FONT", "Čínské písmo (iQue)" },
    { "FONT_DESC", "Zapne čínské písmo z ROM iQue, takže nativní texty SM64, jako dialogy a názvy úrovní, lze vykreslit čínsky. Písmo má jen 1072 znaků, proto v čínských rom hacích často chybí znaky." },
    { "DJUI_FONT", "Čínské písmo (DJUI)" },
    { "DJUI_FONT_DESC", "Zapne písmo Unifont z čínské lokalizace sm64coopdx, takže nativní texty SM64, jako dialogy a názvy úrovní, lze vykreslit čínsky. Písmo má 6791 znaků, takže v čínských rom hacích znaky většinou nechybí." },
    { "DJUI_MODERN_FONT", "Textové písmo (djui_modern)" },
    { "DJUI_MODERN_FONT_DESC", "Zapne vektorové písmo z djui_modern, takže nativní texty SM64, jako dialogy a názvy úrovní, lze vykreslit čínsky i japonsky (27961 glyfů; znaky mimo plnou šířku se nemění, aby zůstalo zachováno rozvržení. Výchozí písmo je WenYuan Rounded SC; v adresáři písem ho můžete nahradit souborem s příponou _iquedx. Protože se znaky hodně liší od původních, mohou působit nesourodě; pomoci může DynOS balíček nahrazující původní znaky, například přiložený SM64-Reloaded-HUD)." },
    { "TEXT", "Čínský text (iQue)" },
    { "TEXT_DESC", "Zapne čínský text z ROM iQue, například dialogy a texty nabídky pauzy. Vyžaduje čínské písmo." },
    { "TEXTURES", "Čínské textury (iQue)" },
    { "TEXTURES_DESC", "Zapne čínské textury z ROM iQue, například ikony ukazatele energie." },
    { "TITLES", "Barevné čínské titulky (iQue)" },
    { "TITLES_DESC", "Zapne barevné čínské titulky z ROM iQue. Mají vlastní sadu 124 znaků, například „Pauza“ a „Nejlepší skóre“." },
};

static const struct Sm64IqueDxLangEntry sLang_Dutch[] = {
    { "TITLE", "SM64IQUEDX" },
    { "MENU_ENTRY", "sm64iquedx-instellingen" },
    { "FONT", "Chinees lettertype (iQue)" },
    { "FONT_DESC", "Schakelt het Chinese lettertype uit de iQue-ROM in, zodat native SM64-teksten zoals dialogen en niveaunamen in het Chinees kunnen worden getekend. Het lettertype heeft maar 1072 glyphs, dus in Chinese romhacks ontbreken vaak tekens." },
    { "DJUI_FONT", "Chinees lettertype (DJUI)" },
    { "DJUI_FONT_DESC", "Schakelt het Unifont-lettertype uit de Chinese sm64coopdx-vertaling in, zodat native SM64-teksten zoals dialogen en niveaunamen in het Chinees kunnen worden getekend. Dat lettertype heeft 6791 glyphs, dus in Chinese romhacks ontbreken zelden tekens." },
    { "DJUI_MODERN_FONT", "Tekstlettertype (djui_modern)" },
    { "DJUI_MODERN_FONT_DESC", "Schakelt het vectorlettertype van djui_modern in, zodat native SM64-teksten zoals dialogen en niveaunamen in het Chinees en Japans kunnen worden getekend (27961 glyphs; tekens die niet de volledige breedte hebben blijven ongewijzigd zodat de opmaak hetzelfde blijft. Het standaardlettertype is WenYuan Rounded SC; je kunt het vervangen door een lettertypebestand met de suffix _iquedx in de fontmap te plaatsen. Omdat de letters erg verschillen van de originele kunnen ze vreemd overkomen; een DynOS-pakket dat de originele tekens vervangt kan helpen, zoals de meegeleverde SM64-Reloaded-HUD)." },
    { "TEXT", "Chinese tekst (iQue)" },
    { "TEXT_DESC", "Schakelt de Chinese tekst uit de iQue-ROM in, zoals dialogen en teksten in het pauzemenu. Vereist het Chinese lettertype." },
    { "TEXTURES", "Chinese texturen (iQue)" },
    { "TEXTURES_DESC", "Schakelt de Chinese texturen uit de iQue-ROM in, zoals de pictogrammen van de energiemeter." },
    { "TITLES", "Gekleurde Chinese titels (iQue)" },
    { "TITLES_DESC", "Schakelt de gekleurde Chinese titels uit de iQue-ROM in. Ze hebben hun eigen set van 124 glyphs, zoals pauze en topscore." },
};

static const struct Sm64IqueDxLangEntry sLang_English[] = {
    { "TITLE", "SM64IQUEDX" },
    { "MENU_ENTRY", "sm64iquedx Settings" },
    { "FONT", "Chinese Font (iQue)" },
    { "FONT_DESC", "Enables the Chinese font from the iQue ROM, so native SM64 text such as dialog and course names can be drawn in Chinese. The font has only 1072 glyphs, so Chinese rom hacks often show missing characters." },
    { "DJUI_FONT", "Chinese Font (DJUI)" },
    { "DJUI_FONT_DESC", "Enables the Unifont font from the Chinese sm64coopdx localisation, so native SM64 text such as dialog and course names can be drawn in Chinese. That font has 6791 glyphs, so Chinese rom hacks rarely show missing characters." },
    { "DJUI_MODERN_FONT", "Text Font (djui_modern)" },
    { "DJUI_MODERN_FONT_DESC", "Enables the vector font from djui_modern, so native SM64 text such as dialog and course names can be drawn in Chinese and Japanese (27961 glyphs; non-full-width characters are not replaced so the layout does not change. The default font is WenYuan Rounded SC; you can replace it by placing a font file ending in _iquedx in the font directory. Its letters differ a lot from the vanilla ones and may look out of place; a DynOS pack that replaces the vanilla characters can help, such as the bundled SM64-Reloaded-HUD)." },
    { "TEXT", "Chinese Text (iQue)" },
    { "TEXT_DESC", "Enables the Chinese text from the iQue ROM, such as dialog and pause menu strings. Requires a Chinese font." },
    { "TEXTURES", "Chinese Textures (iQue)" },
    { "TEXTURES_DESC", "Enables the Chinese textures from the iQue ROM, such as the power meter icons." },
    { "TITLES", "Colourful Chinese Titles (iQue)" },
    { "TITLES_DESC", "Enables the colourful Chinese titles from the iQue ROM, which ship with their own 124-glyph set, such as the pause and high score titles." },
};

static const struct Sm64IqueDxLangEntry sLang_French[] = {
    { "TITLE", "SM64IQUEDX" },
    { "MENU_ENTRY", "Paramètres sm64iquedx" },
    { "FONT", "Police chinoise (iQue)" },
    { "FONT_DESC", "Active la police chinoise de la ROM iQue, pour que les textes natifs de SM64 (dialogues, noms de niveaux…) puissent s'afficher en chinois. La police iQue ne compte que 1072 glyphes, il manque donc souvent des caractères dans les romhacks chinois." },
    { "DJUI_FONT", "Police chinoise (DJUI)" },
    { "DJUI_FONT_DESC", "Active la police Unifont de la traduction chinoise de sm64coopdx, pour que les textes natifs de SM64 (dialogues, noms de niveaux…) puissent s'afficher en chinois. Cette police compte 6791 glyphes, il manque donc rarement des caractères dans les romhacks chinois." },
    { "DJUI_MODERN_FONT", "Police de texte (djui_modern)" },
    { "DJUI_MODERN_FONT_DESC", "Active la police vectorielle de djui_modern, pour que les textes natifs de SM64 (dialogues, noms de niveaux…) puissent s'afficher en chinois et en japonais (27961 glyphes ; les caractères non pleine chasse ne sont pas modifiés pour conserver la mise en page. La police par défaut est WenYuan Rounded SC ; vous pouvez la remplacer en plaçant un fichier de police terminant par _iquedx dans le dossier des polices. Comme les lettres sont très différentes de celles d'origine, cela peut paraître décalé ; un pack DynOS remplaçant les caractères d'origine peut aider, comme le SM64-Reloaded-HUD fourni)." },
    { "TEXT", "Textes chinois (iQue)" },
    { "TEXT_DESC", "Active les textes chinois de la ROM iQue (dialogues, menu pause…). Nécessite la police chinoise." },
    { "TEXTURES", "Textures chinoises (iQue)" },
    { "TEXTURES_DESC", "Active les textures chinoises de la ROM iQue, comme les icônes de la jauge d'énergie." },
    { "TITLES", "Titres chinois colorés (iQue)" },
    { "TITLES_DESC", "Active les titres chinois colorés de la ROM iQue. Ils embarquent leur propre jeu de 124 glyphes, comme les titres pause et meilleur score." },
};

static const struct Sm64IqueDxLangEntry sLang_German[] = {
    { "TITLE", "SM64IQUEDX" },
    { "MENU_ENTRY", "sm64iquedx-Einstellungen" },
    { "FONT", "Chinesische Schrift (iQue)" },
    { "FONT_DESC", "Aktiviert die chinesische Schrift aus der iQue-ROM, damit native SM64-Texte wie Dialoge und Kursnamen auf Chinesisch dargestellt werden können. Die Schrift enthält nur 1072 Glyphen, daher fehlen bei chinesischen Rom-Hacks oft Zeichen." },
    { "DJUI_FONT", "Chinesische Schrift (DJUI)" },
    { "DJUI_FONT_DESC", "Aktiviert die Unifont-Schrift aus der chinesischen sm64coopdx-Übersetzung, damit native SM64-Texte wie Dialoge und Kursnamen auf Chinesisch dargestellt werden können. Diese Schrift enthält 6791 Glyphen, daher fehlen bei chinesischen Rom-Hacks selten Zeichen." },
    { "DJUI_MODERN_FONT", "Textschrift (djui_modern)" },
    { "DJUI_MODERN_FONT_DESC", "Aktiviert die Vektorschrift von djui_modern, damit native SM64-Texte wie Dialoge und Kursnamen auf Chinesisch und Japanisch dargestellt werden können (27961 Glyphen; Zeichen ohne volle Breite werden nicht ersetzt, damit das Layout unverändert bleibt. Die Standardschrift ist WenYuan Rounded SC; Sie können sie ersetzen, indem Sie eine Schriftdatei mit der Endung _iquedx im Schriftenverzeichnis ablegen. Da sich die lateinischen Zeichen stark von den originalen unterscheiden, kann das befremdlich wirken; ein DynOS-Paket, das die Originalzeichen ersetzt, kann helfen, etwa das mitgelieferte SM64-Reloaded-HUD)." },
    { "TEXT", "Chinesischer Text (iQue)" },
    { "TEXT_DESC", "Aktiviert den chinesischen Text aus der iQue-ROM, etwa Dialoge und Texte im Pausenmenü. Erfordert die chinesische Schrift." },
    { "TEXTURES", "Chinesische Texturen (iQue)" },
    { "TEXTURES_DESC", "Aktiviert die chinesischen Texturen aus der iQue-ROM, etwa die Symbole der Energieleiste." },
    { "TITLES", "Farbige chinesische Titel (iQue)" },
    { "TITLES_DESC", "Aktiviert die farbigen chinesischen Titel aus der iQue-ROM. Sie bringen einen eigenen Satz von 124 Glyphen mit, etwa für Pause und Highscore." },
};

static const struct Sm64IqueDxLangEntry sLang_Italian[] = {
    { "TITLE", "SM64IQUEDX" },
    { "MENU_ENTRY", "Impostazioni sm64iquedx" },
    { "FONT", "Font cinese (iQue)" },
    { "FONT_DESC", "Attiva il font cinese della ROM iQue, così i testi nativi di SM64 come dialoghi e nomi dei corsi possono essere disegnati in cinese. Il font ha solo 1072 glifi, quindi nelle rom hack cinesi mancano spesso caratteri." },
    { "DJUI_FONT", "Font cinese (DJUI)" },
    { "DJUI_FONT_DESC", "Attiva il font Unifont della localizzazione cinese di sm64coopdx, così i testi nativi di SM64 come dialoghi e nomi dei corsi possono essere disegnati in cinese. Quel font ha 6791 glifi, quindi nelle rom hack cinesi raramente mancano caratteri." },
    { "DJUI_MODERN_FONT", "Font di testo (djui_modern)" },
    { "DJUI_MODERN_FONT_DESC", "Attiva il font vettoriale di djui_modern, così i testi nativi di SM64 come dialoghi e nomi dei corsi possono essere disegnati in cinese e giapponese (27961 glifi; i caratteri non a larghezza piena non vengono sostituiti per mantenere invariata l'impaginazione. Il font predefinito è WenYuan Rounded SC; puoi sostituirlo mettendo nella cartella dei font un file con suffisso _iquedx. Poiché le lettere sono molto diverse da quelle originali, potrebbero risultare fuori luogo; un pacchetto DynOS che sostituisce i caratteri originali può aiutare, come lo SM64-Reloaded-HUD incluso)." },
    { "TEXT", "Testo cinese (iQue)" },
    { "TEXT_DESC", "Attiva il testo cinese della ROM iQue, come i dialoghi e i testi del menu di pausa. Richiede il font cinese." },
    { "TEXTURES", "Texture cinesi (iQue)" },
    { "TEXTURES_DESC", "Attiva le texture cinesi della ROM iQue, come le icone del misuratore di energia." },
    { "TITLES", "Titoli cinesi colorati (iQue)" },
    { "TITLES_DESC", "Attiva i titoli cinesi colorati della ROM iQue. Includono un proprio set di 124 glifi, come quelli di pausa e record." },
};

static const struct Sm64IqueDxLangEntry sLang_Japanese[] = {
    { "TITLE", "SM64IQUEDX" },
    { "MENU_ENTRY", "sm64iquedx 設定" },
    { "FONT", "中国語フォント（iQue）" },
    { "FONT_DESC", "iQue ROM の中国語フォントを有効にし、セリフやコース名などの SM64 標準テキストを中国語で描画できるようにします。フォントは 1072 字のみのため、中国語の ROM ハックでは文字が欠けることがあります。" },
    { "DJUI_FONT", "中国語フォント（DJUI）" },
    { "DJUI_FONT_DESC", "sm64coopdx 中国語版の Unifont フォントを有効にし、セリフやコース名などの SM64 標準テキストを中国語で描画できるようにします。このフォントは 6791 字あるため、中国語の ROM ハックでも文字が欠けにくくなります。" },
    { "DJUI_MODERN_FONT", "テキストフォント（djui_modern）" },
    { "DJUI_MODERN_FONT_DESC", "djui_modern のベクターフォントを有効にし、セリフやコース名などの SM64 標準テキストを中国語と日本語で描画できるようにします（27961 字形。レイアウトを変えないため、全角以外の文字は置き換えません。既定のフォントは文淵圓体（WenYuan Rounded SC）で、フォントフォルダに _iquedx で終わるフォントファイルを置くと置き換えられます。英字は元のフォントと大きく異なるため違和感が出ることがあります。元の文字を置き換える DynOS パックを使うと緩和できます。付属の SM64-Reloaded-HUD など）。" },
    { "TEXT", "中国語テキスト（iQue）" },
    { "TEXT_DESC", "iQue ROM の中国語テキスト（セリフやポーズメニューの文言など）を有効にします。中国語フォントが必要です。" },
    { "TEXTURES", "中国語テクスチャ（iQue）" },
    { "TEXTURES_DESC", "iQue ROM の中国語テクスチャ（パワーメーターのアイコンなど）を有効にします。" },
    { "TITLES", "中国語カラータイトル（iQue）" },
    { "TITLES_DESC", "iQue ROM の中国語カラータイトルを有効にします。専用の 124 字フォントを含み、「ポーズ」「ハイスコア」などが対象です。" },
};

static const struct Sm64IqueDxLangEntry sLang_Polish[] = {
    { "TITLE", "SM64IQUEDX" },
    { "MENU_ENTRY", "Ustawienia sm64iquedx" },
    { "FONT", "Czcionka chińska (iQue)" },
    { "FONT_DESC", "Włącza chińską czcionkę z ROM-u iQue, dzięki czemu natywne teksty SM64, takie jak dialogi i nazwy poziomów, mogą być rysowane po chińsku. Czcionka ma tylko 1072 glify, więc w chińskich romhackach często brakuje znaków." },
    { "DJUI_FONT", "Czcionka chińska (DJUI)" },
    { "DJUI_FONT_DESC", "Włącza czcionkę Unifont z chińskiej lokalizacji sm64coopdx, dzięki czemu natywne teksty SM64, takie jak dialogi i nazwy poziomów, mogą być rysowane po chińsku. Czcionka ma 6791 glifów, więc w chińskich romhackach rzadko brakuje znaków." },
    { "DJUI_MODERN_FONT", "Czcionka tekstu (djui_modern)" },
    { "DJUI_MODERN_FONT_DESC", "Włącza czcionkę wektorową z djui_modern, dzięki czemu natywne teksty SM64, takie jak dialogi i nazwy poziomów, mogą być rysowane po chińsku i japońsku (27961 glifów; znaki inne niż pełnej szerokości nie są zastępowane, aby układ pozostał bez zmian. Domyślną czcionką jest WenYuan Rounded SC; można ją zastąpić, umieszczając w katalogu czcionek plik z sufiksem _iquedx. Ponieważ litery różnią się znacznie od oryginalnych, może to wyglądać nie na miejscu; pomóc może pakiet DynOS zastępujący oryginalne znaki, np. dołączony SM64-Reloaded-HUD)." },
    { "TEXT", "Tekst chiński (iQue)" },
    { "TEXT_DESC", "Włącza chiński tekst z ROM-u iQue, na przykład dialogi i teksty menu pauzy. Wymaga chińskiej czcionki." },
    { "TEXTURES", "Chińskie tekstury (iQue)" },
    { "TEXTURES_DESC", "Włącza chińskie tekstury z ROM-u iQue, takie jak ikony paska energii." },
    { "TITLES", "Kolorowe chińskie tytuły (iQue)" },
    { "TITLES_DESC", "Włącza kolorowe chińskie tytuły z ROM-u iQue. Mają własny zestaw 124 glifów, na przykład „Pauza” i „Najlepszy wynik”." },
};

static const struct Sm64IqueDxLangEntry sLang_Portuguese[] = {
    { "TITLE", "SM64IQUEDX" },
    { "MENU_ENTRY", "Configurações do sm64iquedx" },
    { "FONT", "Fonte chinesa (iQue)" },
    { "FONT_DESC", "Ativa a fonte chinesa da ROM do iQue, para que textos nativos do SM64, como diálogos e nomes de fases, possam ser desenhados em chinês. A fonte tem apenas 1072 glifos, por isso rom hacks chineses costumam mostrar caracteres faltando." },
    { "DJUI_FONT", "Fonte chinesa (DJUI)" },
    { "DJUI_FONT_DESC", "Ativa a fonte Unifont da localização chinesa do sm64coopdx, para que textos nativos do SM64, como diálogos e nomes de fases, possam ser desenhados em chinês. Essa fonte tem 6791 glifos, por isso rom hacks chineses raramente mostram caracteres faltando." },
    { "DJUI_MODERN_FONT", "Fonte de texto (djui_modern)" },
    { "DJUI_MODERN_FONT_DESC", "Ativa a fonte vetorial do djui_modern, para que textos nativos do SM64, como diálogos e nomes de fases, possam ser desenhados em chinês e japonês (27961 glifos; caracteres que não são de largura total não são substituídos, para manter a diagramação. A fonte padrão é WenYuan Rounded SC; você pode substituí-la colocando um arquivo de fonte com sufixo _iquedx na pasta de fontes. Como as letras são muito diferentes das originais, pode parecer fora de lugar; um pacote DynOS que substitua os caracteres originais pode ajudar, como o SM64-Reloaded-HUD incluído)." },
    { "TEXT", "Texto chinês (iQue)" },
    { "TEXT_DESC", "Ativa o texto chinês da ROM do iQue, como diálogos e textos do menu de pausa. Requer a fonte chinesa." },
    { "TEXTURES", "Texturas chinesas (iQue)" },
    { "TEXTURES_DESC", "Ativa as texturas chinesas da ROM do iQue, como os ícones do medidor de energia." },
    { "TITLES", "Títulos chineses coloridos (iQue)" },
    { "TITLES_DESC", "Ativa os títulos chineses coloridos da ROM do iQue. Eles trazem o próprio conjunto de 124 glifos, como os de pausa e recorde." },
};

static const struct Sm64IqueDxLangEntry sLang_Russian[] = {
    { "TITLE", "SM64IQUEDX" },
    { "MENU_ENTRY", "Настройки sm64iquedx" },
    { "FONT", "Китайский шрифт (iQue)" },
    { "FONT_DESC", "Включает китайский шрифт из ROM iQue, чтобы штатные тексты SM64 — диалоги, названия уровней и другие — отображались по-китайски. В шрифте всего 1072 глифа, поэтому в китайских ромхаках часто не хватает символов." },
    { "DJUI_FONT", "Китайский шрифт (DJUI)" },
    { "DJUI_FONT_DESC", "Включает шрифт Unifont из китайской локализации sm64coopdx, чтобы штатные тексты SM64 — диалоги, названия уровней и другие — отображались по-китайски. В шрифте 6791 глиф, поэтому в китайских ромхаках символы почти не пропадают." },
    { "DJUI_MODERN_FONT", "Шрифт текста (djui_modern)" },
    { "DJUI_MODERN_FONT_DESC", "Включает векторный шрифт из djui_modern, чтобы штатные тексты SM64 — диалоги, названия уровней и другие — отображались на китайском и японском (27961 глиф; символы неполной ширины не заменяются, чтобы сохранить вёрстку. Шрифт по умолчанию — WenYuan Rounded SC; его можно заменить, положив в папку шрифтов файл с суффиксом _iquedx. Поскольку латинские буквы сильно отличаются от исходных, это может выглядеть непривычно; помочь может DynOS-пакет, заменяющий исходные символы, например прилагаемый SM64-Reloaded-HUD)." },
    { "TEXT", "Китайский текст (iQue)" },
    { "TEXT_DESC", "Включает китайский текст из ROM iQue: диалоги, строки меню паузы и прочее. Требуется китайский шрифт." },
    { "TEXTURES", "Китайские текстуры (iQue)" },
    { "TEXTURES_DESC", "Включает китайские текстуры из ROM iQue, например значки шкалы энергии." },
    { "TITLES", "Цветные китайские заголовки (iQue)" },
    { "TITLES_DESC", "Включает цветные китайские заголовки из ROM iQue. Они идут с собственным набором из 124 глифов, например «Пауза» и «Лучший счёт»." },
};

static const struct Sm64IqueDxLangEntry sLang_Spanish[] = {
    { "TITLE", "SM64IQUEDX" },
    { "MENU_ENTRY", "Ajustes de sm64iquedx" },
    { "FONT", "Fuente china (iQue)" },
    { "FONT_DESC", "Activa la fuente china de la ROM de iQue para que los textos nativos de SM64, como los diálogos y los nombres de niveles, se puedan dibujar en chino. La fuente solo tiene 1072 glifos, así que en las romhacks chinas suelen faltar caracteres." },
    { "DJUI_FONT", "Fuente china (DJUI)" },
    { "DJUI_FONT_DESC", "Activa la fuente Unifont de la localización china de sm64coopdx para que los textos nativos de SM64, como los diálogos y los nombres de niveles, se puedan dibujar en chino. Esa fuente tiene 6791 glifos, así que en las romhacks chinas rara vez faltan caracteres." },
    { "DJUI_MODERN_FONT", "Fuente de texto (djui_modern)" },
    { "DJUI_MODERN_FONT_DESC", "Activa la fuente vectorial de djui_modern para que los textos nativos de SM64, como los diálogos y los nombres de niveles, se puedan dibujar en chino y japonés (27961 glifos; los caracteres que no son de ancho completo no se sustituyen para mantener el diseño. La fuente predeterminada es WenYuan Rounded SC; puedes reemplazarla colocando un archivo de fuente con sufijo _iquedx en la carpeta de fuentes. Como las letras difieren mucho de las originales, puede resultar extraño; un paquete de DynOS que sustituya los caracteres originales puede ayudar, como el SM64-Reloaded-HUD incluido)." },
    { "TEXT", "Texto chino (iQue)" },
    { "TEXT_DESC", "Activa el texto chino de la ROM de iQue, como los diálogos y los textos del menú de pausa. Requiere la fuente china." },
    { "TEXTURES", "Texturas chinas (iQue)" },
    { "TEXTURES_DESC", "Activa las texturas chinas de la ROM de iQue, como los iconos del medidor de energía." },
    { "TITLES", "Títulos chinos en color (iQue)" },
    { "TITLES_DESC", "Activa los títulos chinos en color de la ROM de iQue. Incluyen su propio conjunto de 124 glifos, como los de pausa y máxima puntuación." },
};

struct Sm64IqueDxLangTable { const char *name; const struct Sm64IqueDxLangEntry *entries; unsigned int count; };

static const struct Sm64IqueDxLangTable sSm64IqueDxLangTables[] = {
    { "Chinese", sLang_Chinese, 14u },
    { "Czech", sLang_Czech, 14u },
    { "Dutch", sLang_Dutch, 14u },
    { "English", sLang_English, 14u },
    { "French", sLang_French, 14u },
    { "German", sLang_German, 14u },
    { "Italian", sLang_Italian, 14u },
    { "Japanese", sLang_Japanese, 14u },
    { "Polish", sLang_Polish, 14u },
    { "Portuguese", sLang_Portuguese, 14u },
    { "Russian", sLang_Russian, 14u },
    { "Spanish", sLang_Spanish, 14u },
};
