/**
 * @file janus_gui.cpp
 * @brief Native C++/Qt6 Desktop GUI Implementation for Janus (v0.5.1).
 * Features right-aligned MenuBar (Settings ⚙️, Help ❓), country flags (🇬🇧 UK flag for English),
 * expanded i18n support (EN, IT, ES, FR, DE, RU, ZH, JP, KO, AR), and QSettings persistence.
 */

#include "janus_gui.h"
#include "janus_flags.h"
#include <QFileDialog>
#include <QMessageBox>
#include <QImageReader>
#include <QPixmap>
#include <QStatusBar>
#include <QTimer>
#include <QCoreApplication>
#include <QScrollBar>
#include <QDesktopServices>
#include <QUrl>
#include <algorithm>

/* --- Janusi18n Multilingual System --- */
JanusLang Janusi18n::current_lang = JanusLang::English;
bool Janusi18n::use_system_lang = true;

void Janusi18n::init() {
    QSettings settings("LeonardoCorato", "JanusPhotoFinder");
    use_system_lang = settings.value("use_system_lang", true).toBool();
    int lang_idx = settings.value("language", (int)JanusLang::English).toInt();
    current_lang = (JanusLang)lang_idx;
}

JanusLang Janusi18n::detect_system_lang() {
    QLocale sys = QLocale::system();
    QString lang_code = sys.name().left(2).toLower();
    if (lang_code == "it") return JanusLang::Italian;
    if (lang_code == "es") return JanusLang::Spanish;
    if (lang_code == "fr") return JanusLang::French;
    if (lang_code == "de") return JanusLang::German;
    if (lang_code == "ru") return JanusLang::Russian;
    if (lang_code == "zh") return JanusLang::Chinese;
    if (lang_code == "ja") return JanusLang::Japanese;
    if (lang_code == "ko") return JanusLang::Korean;
    if (lang_code == "ar") return JanusLang::Arabic;
    if (lang_code == "ro") return JanusLang::Romanian;
    if (lang_code == "pt") return JanusLang::Portuguese;
    return JanusLang::English;
}

JanusLang Janusi18n::get_effective_language() {
    if (use_system_lang) {
        return detect_system_lang();
    }
    return current_lang;
}

void Janusi18n::set_language(JanusLang lang, bool use_system) {
    current_lang = lang;
    use_system_lang = use_system;

    QSettings settings("LeonardoCorato", "JanusPhotoFinder");
    settings.setValue("use_system_lang", use_system);
    settings.setValue("language", (int)lang);
}

QString Janusi18n::tr(const QString &key) {
    JanusLang lang = get_effective_language();

    static const std::map<QString, std::map<JanusLang, QString>> dict = {
        {"CFG_TITLE", {
            {JanusLang::English, "C++ Native Scan Configuration"},
            {JanusLang::Italian, "Configurazione Scansione Nativa C++"},
            {JanusLang::Spanish, "Configuración de Escaneo C++"},
            {JanusLang::French, "Configuration du Scan C++"},
            {JanusLang::German, "C++ Scan-Konfiguration"},
            {JanusLang::Russian, "Конфигурация Сканирования C++"},
            {JanusLang::Chinese, "C++ 原生扫描配置"},
            {JanusLang::Japanese, "C++ ネイティブスキャン設定"},
            {JanusLang::Korean, "C++ 네이티브 검사 설정"},
            {JanusLang::Arabic, "إعدادات فحص C++ المتقدمة"},
            {JanusLang::Romanian, "Configurare Scanare C++"},
            {JanusLang::Portuguese, "Configuração de Verificação C++"}
        }},
        {"ADD_DIR", {
            {JanusLang::English, "📁 Add Folder..."},
            {JanusLang::Italian, "📁 Aggiungi Cartella..."},
            {JanusLang::Spanish, "📁 Añadir Carpeta..."},
            {JanusLang::French, "📁 Ajouter un Dossier..."},
            {JanusLang::German, "📁 Ordner Hinzufügen..."},
            {JanusLang::Russian, "📁 Добавить Папку..."},
            {JanusLang::Chinese, "📁 添加文件夹..."},
            {JanusLang::Japanese, "📁 フォルダを追加..."},
            {JanusLang::Korean, "📁 폴더 추가..."},
            {JanusLang::Arabic, "📁 إضافة مجلد..."},
            {JanusLang::Romanian, "📁 Adaugă Folder..."},
            {JanusLang::Portuguese, "📁 Adicionar Pasta..."}
        }},
        {"CLEAR_DIRS", {
            {JanusLang::English, "Clear"},
            {JanusLang::Italian, "Pulisci"},
            {JanusLang::Spanish, "Limpiar"},
            {JanusLang::French, "Effacer"},
            {JanusLang::German, "Bereinigen"},
            {JanusLang::Russian, "Очистить"},
            {JanusLang::Chinese, "清除"},
            {JanusLang::Japanese, "クリア"},
            {JanusLang::Korean, "지우기"},
            {JanusLang::Arabic, "مسح"},
            {JanusLang::Romanian, "Curăță"},
            {JanusLang::Portuguese, "Limpar"}
        }},
        {"NO_DIR", {
            {JanusLang::English, "No folder selected"},
            {JanusLang::Italian, "Nessuna cartella selezionata"},
            {JanusLang::Spanish, "Ninguna carpeta seleccionada"},
            {JanusLang::French, "Aucun dossier sélectionné"},
            {JanusLang::German, "Kein Ordner ausgewählt"},
            {JanusLang::Russian, "Папка не выбрана"},
            {JanusLang::Chinese, "未选择文件夹"},
            {JanusLang::Japanese, "フォルダが選択されていません"},
            {JanusLang::Korean, "선택된 폴더 없음"},
            {JanusLang::Arabic, "لم يتم تحديد أي مجلد"},
            {JanusLang::Romanian, "Niciun folder selectat"},
            {JanusLang::Portuguese, "Nenhuma pasta selecionada"}
        }},
        {"MODE_EXACT", {
            {JanusLang::English, "Exact Duplicates (Bit-by-Bit / SHA-256 in C++)"},
            {JanusLang::Italian, "Duplicati Esatti (Bit-per-Bit / SHA-256 in C++)"},
            {JanusLang::Spanish, "Duplicados Exactos (Bit por Bit / SHA-256)"},
            {JanusLang::French, "Doublons Exacts (Bit à Bit / SHA-256)"},
            {JanusLang::German, "Exakte Duplikate (Bit-für-Bit / SHA-256)"},
            {JanusLang::Russian, "Точные Дубликаты (Бит-в-Бит / SHA-256)"},
            {JanusLang::Chinese, "精确重复项 (逐位 / SHA-256)"},
            {JanusLang::Japanese, "完全重複 (ビット単位 / SHA-256)"},
            {JanusLang::Korean, "정확한 중복 (비트 단위 / SHA-256)"},
            {JanusLang::Arabic, "تطابق تام (بت بت / SHA-256)"},
            {JanusLang::Romanian, "Duplicate Exacte (Bit-cu-Bit / SHA-256)"},
            {JanusLang::Portuguese, "Duplicadas Exatas (Bit a Bit / SHA-256)"}
        }},
        {"MODE_PERCEPTUAL", {
            {JanusLang::English, "Visual Duplicates (dHash SIMD - Same photo, different resolution/format)"},
            {JanusLang::Italian, "Duplicati Visivi (dHash SIMD - Stessa foto, diversi formati/risoluzioni)"},
            {JanusLang::Spanish, "Duplicados Visuales (dHash SIMD - Misma foto, diferente resolución/formato)"},
            {JanusLang::French, "Doublons Visuels (dHash SIMD - Même photo, formats différents)"},
            {JanusLang::German, "Visuelle Duplikate (dHash SIMD - Gleiches Foto, verschiedene Auflösungen)"},
            {JanusLang::Russian, "Визуальные Дубликаты (dHash SIMD - Разные форматы/разрешения)"},
            {JanusLang::Chinese, "视觉重复项 (dHash SIMD - 同图不同分辨率)"},
            {JanusLang::Japanese, "似た画像 (dHash SIMD - 解像度・フォーマット違い)"},
            {JanusLang::Korean, "시각적 중복 (dHash SIMD - 해상도/포맷 차이)"},
            {JanusLang::Arabic, "تطابق بصري (dHash SIMD - نفس الصورة بجودات مختلفة)"},
            {JanusLang::Romanian, "Duplicate Vizuale (dHash SIMD - Aceeași poză, rezoluții diferite)"},
            {JanusLang::Portuguese, "Duplicadas Visuais (dHash SIMD - Mesma foto, resoluções diferentes)"}
        }},
        {"THRESHOLD_TITLE", {
            {JanusLang::English, "Similarity Tolerance (dHash Bit Distance):"},
            {JanusLang::Italian, "Tolleranza Similarità (Distanza Bit dHash):"},
            {JanusLang::Spanish, "Tolerancia de Similitud (Distancia de Bits dHash):"},
            {JanusLang::French, "Tolérance de Similarité (Distance de Bits dHash) :"},
            {JanusLang::German, "Ähnlichkeitstoleranz (dHash-Bitabstand):"},
            {JanusLang::Russian, "Порог Сходства (Битовое Расстояние dHash):"},
            {JanusLang::Chinese, "相似度容差 (dHash 比特距离):"},
            {JanusLang::Japanese, "類似度の許容値 (dHash ビット距離):"},
            {JanusLang::Korean, "유사도 허용 오차 (dHash 비트 거리):"},
            {JanusLang::Arabic, "نسبة التسامح في التشابه (مسافة بتات dHash):"},
            {JanusLang::Romanian, "Toleranță Similaritate (Distanță Biti dHash):"},
            {JanusLang::Portuguese, "Tolerância de Similaridade (Distância de Bits dHash):"}
        }},
        {"COLOR_STRICT_TITLE", {
            {JanusLang::English, "Distinguish Black & White / Color"},
            {JanusLang::Italian, "Distingui foto in Bianco/Nero e Colori"},
            {JanusLang::Spanish, "Diferenciar fotos en blanco/negro y color"},
            {JanusLang::French, "Distinguer photos Noir&Blanc et Couleur"},
            {JanusLang::German, "Schwarz-Weiß und Farbfotos unterscheiden"},
            {JanusLang::Russian, "Различать ч/б и цветные фотографии"},
            {JanusLang::Chinese, "区分黑白与彩色照片"},
            {JanusLang::Japanese, "白黒写真とカラー写真を区別する"},
            {JanusLang::Korean, "흑백 사진과 컬러 사진 구분"},
            {JanusLang::Arabic, "التمييز بين الصور الأبيض/الأسود والملونة"},
            {JanusLang::Romanian, "Distingeți fotografiile Alb/Negru și Color"},
            {JanusLang::Portuguese, "Diferenciar fotos em Preto/Branco e Coloridas"}
        }},
        {"BTN_START", {
            {JanusLang::English, "▶ START SCAN"},
            {JanusLang::Italian, "▶ AVVIA SCANSIONE"},
            {JanusLang::Spanish, "▶ INICIAR ESCANEO"},
            {JanusLang::French, "▶ LANCER LE SCAN"},
            {JanusLang::German, "▶ SCAN STARTEN"},
            {JanusLang::Russian, "▶ НАЧАТЬ СКАН"},
            {JanusLang::Chinese, "▶ 开始扫描"},
            {JanusLang::Japanese, "▶ スキャン開始"},
            {JanusLang::Korean, "▶ 검사 시작"},
            {JanusLang::Arabic, "▶ بدء الفحص"},
            {JanusLang::Romanian, "▶ PORNEȘTE SCANAREA"},
            {JanusLang::Portuguese, "▶ INICIAR VERIFICAÇÃO"}
        }},
        {"BTN_STOP", {
            {JanusLang::English, "⏹ Cancel"},
            {JanusLang::Italian, "⏹ Annulla"},
            {JanusLang::Spanish, "⏹ Cancelar"},
            {JanusLang::French, "⏹ Annuler"},
            {JanusLang::German, "⏹ Abbrechen"},
            {JanusLang::Russian, "⏹ Отмена"},
            {JanusLang::Chinese, "⏹ 取消"},
            {JanusLang::Japanese, "⏹ キャンセル"},
            {JanusLang::Korean, "⏹ 취소"},
            {JanusLang::Arabic, "⏹ إلغاء"},
            {JanusLang::Romanian, "⏹ Anulează"},
            {JanusLang::Portuguese, "⏹ Cancelar"}
        }},
        {"SMART_SELECT", {
            {JanusLang::English, "🎯 SELECT SAME FILENAME ONLY"},
            {JanusLang::Italian, "🎯 SELEZIONA SOLO STESSO NOME FILE"},
            {JanusLang::Spanish, "🎯 SELECCIONAR SOLO MISMO NOMBRE"},
            {JanusLang::French, "🎯 SÉLECTIONNER MÊME NOM"},
            {JanusLang::German, "🎯 NUR GLEICHEN DATEINAMEN WÄHLEN"},
            {JanusLang::Russian, "🎯 ВЫБРАТЬ ТОЛЬКО С ТЕМ ЖЕ ИМЕНЕМ"},
            {JanusLang::Chinese, "🎯 仅选择相同文件名"},
            {JanusLang::Japanese, "🎯 同名ファイルのみ選択"},
            {JanusLang::Korean, "🎯 동일 파일명만 선택"},
            {JanusLang::Arabic, "🎯 تحديد نفس اسم الملف فقط"},
            {JanusLang::Romanian, "🎯 SELECTEAZĂ DOAR ACELAȘI NUME"},
            {JanusLang::Portuguese, "🎯 SELECIONAR APENAS MESMO NOME"}
        }},
        {"SELECT_ALL", {
            {JanusLang::English, "☑ Select All Duplicates"},
            {JanusLang::Italian, "☑ Seleziona Tutti i Duplicati"},
            {JanusLang::Spanish, "☑ Seleccionar Todos los Duplicados"},
            {JanusLang::French, "☑ Sélectionner Tous les Doublons"},
            {JanusLang::German, "☑ Alle Duplikate Auswählen"},
            {JanusLang::Russian, "☑ Выбрать Все Дубликаты"},
            {JanusLang::Chinese, "☑ 选择所有重复项"},
            {JanusLang::Japanese, "☑ すべての重複を選択"},
            {JanusLang::Korean, "☑ 모든 중복 항목 선택"},
            {JanusLang::Arabic, "☑ تحديد جميع المكررات"},
            {JanusLang::Romanian, "☑ Selectează Toate Duplicatele"},
            {JanusLang::Portuguese, "☑ Selecionar Todas as Duplicadas"}
        }},
        {"DESELECT_ALL", {
            {JanusLang::English, "☐ Deselect All"},
            {JanusLang::Italian, "☐ Deseleziona Tutti"},
            {JanusLang::Spanish, "☐ Deseleccionar Todo"},
            {JanusLang::French, "☐ Tout Désélectionner"},
            {JanusLang::German, "☐ Alle Abwählen"},
            {JanusLang::Russian, "☐ Снять Выделение"},
            {JanusLang::Chinese, "☐ 全不选"},
            {JanusLang::Japanese, "☐ 全て選択解除"},
            {JanusLang::Korean, "☐ 모든 선택 해제"},
            {JanusLang::Arabic, "☐ إلغاء تحديد الكل"},
            {JanusLang::Romanian, "☐ Deselectează Tot"},
            {JanusLang::Portuguese, "☐ Desmarcar Tudo"}
        }},
        {"LINK_SELECTED", {
            {JanusLang::English, "🔗 Link Selected"},
            {JanusLang::Italian, "🔗 Link a Selezionati"},
            {JanusLang::Spanish, "🔗 Enlazar Seleccionados"},
            {JanusLang::French, "🔗 Lier Sélectionnés"},
            {JanusLang::German, "🔗 Gewählte Verknüpfen"},
            {JanusLang::Russian, "🔗 Связать Выбранное"},
            {JanusLang::Chinese, "🔗 链接选中项"},
            {JanusLang::Japanese, "🔗 選択項目をリンク"},
            {JanusLang::Korean, "🔗 선택 항목 링크"},
            {JanusLang::Arabic, "🔗 ربط المحدد"},
            {JanusLang::Romanian, "🔗 Creează Link la Selectate"},
            {JanusLang::Portuguese, "🔗 Criar Link para Selecionados"}
        }},
        {"DELETE_SELECTED", {
            {JanusLang::English, "🗑️ Delete Selected"},
            {JanusLang::Italian, "🗑️ Elimina Selezionati"},
            {JanusLang::Spanish, "🗑️ Eliminar Seleccionados"},
            {JanusLang::French, "🗑️ Supprimer Sélectionnés"},
            {JanusLang::German, "🗑️ Gewählte Löschen"},
            {JanusLang::Russian, "🗑️ Удалить Выбранное"},
            {JanusLang::Chinese, "🗑️ 删除选中项"},
            {JanusLang::Japanese, "🗑️ 選択項目を削除"},
            {JanusLang::Korean, "🗑️ 선택 항목 삭제"},
            {JanusLang::Arabic, "🗑️ حذف المحدد"},
            {JanusLang::Romanian, "🗑️ Șterge Elementele Selectate"},
            {JanusLang::Portuguese, "🗑️ Excluir Selecionados"}
        }},
        {"MENU_SETTINGS", {
            {JanusLang::English, "Settings"},
            {JanusLang::Italian, "Impostazioni"},
            {JanusLang::Spanish, "Configuración"},
            {JanusLang::French, "Paramètres"},
            {JanusLang::German, "Einstellungen"},
            {JanusLang::Russian, "Настройки"},
            {JanusLang::Chinese, "设置"},
            {JanusLang::Japanese, "設定"},
            {JanusLang::Korean, "설정"},
            {JanusLang::Arabic, "الإعدادات"},
            {JanusLang::Romanian, "Setări"},
            {JanusLang::Portuguese, "Configurações"}
        }},
        {"MENU_LANGUAGE", {
            {JanusLang::English, "Language..."},
            {JanusLang::Italian, "Lingua..."},
            {JanusLang::Spanish, "Idioma..."},
            {JanusLang::French, "Langue..."},
            {JanusLang::German, "Sprache..."},
            {JanusLang::Russian, "Язык..."},
            {JanusLang::Chinese, "语言..."},
            {JanusLang::Japanese, "言語..."},
            {JanusLang::Korean, "언어..."},
            {JanusLang::Arabic, "اللغة..."},
            {JanusLang::Romanian, "Limbă..."},
            {JanusLang::Portuguese, "Idioma..."}
        }},
        {"MENU_HELP", {
            {JanusLang::English, "Help"},
            {JanusLang::Italian, "Guida"},
            {JanusLang::Spanish, "Ayuda"},
            {JanusLang::French, "Aide"},
            {JanusLang::German, "Hilfe"},
            {JanusLang::Russian, "Справка"},
            {JanusLang::Chinese, "帮助"},
            {JanusLang::Japanese, "ヘルプ"},
            {JanusLang::Korean, "도움말"},
            {JanusLang::Arabic, "مساعدة"},
            {JanusLang::Romanian, "Ajutor"},
            {JanusLang::Portuguese, "Ajuda"}
        }},
        {"MENU_ABOUT", {
            {JanusLang::English, "About Janus"},
            {JanusLang::Italian, "Informazioni su Janus"},
            {JanusLang::Spanish, "Acerca de Janus"},
            {JanusLang::French, "À propos de Janus"},
            {JanusLang::German, "Über Janus"},
            {JanusLang::Russian, "О программе Janus"},
            {JanusLang::Chinese, "关于 Janus"},
            {JanusLang::Japanese, "Janus について"},
            {JanusLang::Korean, "Janus 정보"},
            {JanusLang::Arabic, "حول Janus"},
            {JanusLang::Romanian, "Despre Janus"},
            {JanusLang::Portuguese, "Sobre o Janus"}
        }},
        {"USE_SYSTEM_LANG", {
            {JanusLang::English, "Use System Language"},
            {JanusLang::Italian, "Usa Lingua di Sistema"},
            {JanusLang::Spanish, "Usar Idioma del Sistema"},
            {JanusLang::French, "Utiliser la Langue du Système"},
            {JanusLang::German, "System-Sprache Verwenden"},
            {JanusLang::Russian, "Использовать Язык Системы"},
            {JanusLang::Chinese, "使用系统语言"},
            {JanusLang::Japanese, "システム言語を使用"},
            {JanusLang::Korean, "시스템 언어 사용"},
            {JanusLang::Arabic, "استخدام لغة النظام"},
            {JanusLang::Romanian, "Utilizează limba sistemului"},
            {JanusLang::Portuguese, "Usar idioma do sistema"}
        }},
        {"BTN_ROW_LINK_ALL", {
            {JanusLang::English, "Create Links for All Duplicates"},
            {JanusLang::Italian, "Crea Link a Tutti i Duplicati"},
            {JanusLang::Spanish, "Crear Enlaces a Todos los Duplicados"},
            {JanusLang::French, "Créer des Liens pour Tous les Doublons"},
            {JanusLang::German, "Links für Alle Duplikate Erstellen"},
            {JanusLang::Russian, "Создать Ссылки для Всех Дубликатов"},
            {JanusLang::Chinese, "为所有重复项创建链接"},
            {JanusLang::Japanese, "すべての重複にリンクを作成"},
            {JanusLang::Korean, "모든 중복 항목에 링크 생성"},
            {JanusLang::Arabic, "إنشاء روابط لجميع المكررات"},
            {JanusLang::Romanian, "Creează Link la Toate Duplicatele"},
            {JanusLang::Portuguese, "Criar Link para Todas as Duplicadas"}
        }},
        {"BTN_ROW_DEL_ALL", {
            {JanusLang::English, "Delete All Duplicates"},
            {JanusLang::Italian, "Elimina Tutti i Duplicati"},
            {JanusLang::Spanish, "Eliminar Todos los Duplicados"},
            {JanusLang::French, "Supprimer Tous les Doublons"},
            {JanusLang::German, "Alle Duplikate Löschen"},
            {JanusLang::Russian, "Удалить Все Дубликаты"},
            {JanusLang::Chinese, "删除所有重复项"},
            {JanusLang::Japanese, "すべての重複を削除"},
            {JanusLang::Korean, "모든 중복 항목 삭제"},
            {JanusLang::Arabic, "حذف جميع المكررات"},
            {JanusLang::Romanian, "Șterge Toate Duplicatele"},
            {JanusLang::Portuguese, "Excluir Todas as Duplicadas"}
        }},
        {"BTN_CARD_LINK", {
            {JanusLang::English, "Link"},
            {JanusLang::Italian, "Link"},
            {JanusLang::Spanish, "Enlazar"},
            {JanusLang::French, "Lier"},
            {JanusLang::German, "Verknüpfen"},
            {JanusLang::Russian, "Связать"},
            {JanusLang::Chinese, "链接"},
            {JanusLang::Japanese, "リンク"},
            {JanusLang::Korean, "링크"},
            {JanusLang::Arabic, "ربط"},
            {JanusLang::Romanian, "Link"},
            {JanusLang::Portuguese, "Criar Link"}
        }},
        {"BTN_CARD_DEL", {
            {JanusLang::English, "Delete"},
            {JanusLang::Italian, "Elimina"},
            {JanusLang::Spanish, "Eliminar"},
            {JanusLang::French, "Supprimer"},
            {JanusLang::German, "Löschen"},
            {JanusLang::Russian, "Удалить"},
            {JanusLang::Chinese, "删除"},
            {JanusLang::Japanese, "削除"},
            {JanusLang::Korean, "삭제"},
            {JanusLang::Arabic, "حذف"},
            {JanusLang::Romanian, "Șterge"},
            {JanusLang::Portuguese, "Excluir"}
        }},
        {"BTN_CARD_MASTER", {
            {JanusLang::English, "Set Master"},
            {JanusLang::Italian, "Imposta Master"},
            {JanusLang::Spanish, "Establecer Master"},
            {JanusLang::French, "Définir Master"},
            {JanusLang::German, "Als Master Setzen"},
            {JanusLang::Russian, "Сделать Мастером"},
            {JanusLang::Chinese, "设为主图"},
            {JanusLang::Japanese, "マスターに設定"},
            {JanusLang::Korean, "마스터로 설정"},
            {JanusLang::Arabic, "تعيين كرئيسي"},
            {JanusLang::Romanian, "Setează Ca Principal"},
            {JanusLang::Portuguese, "Definir Como Principal"}
        }},
        {"MASTER_FOOTER", {
            {JanusLang::English, "👑 Preferred Master Photo"},
            {JanusLang::Italian, "👑 Foto Master Preferita"},
            {JanusLang::Spanish, "👑 Foto Master Preferida"},
            {JanusLang::French, "👑 Photo Master Préférée"},
            {JanusLang::German, "👑 Bevorzugtes Master-Foto"},
            {JanusLang::Russian, "👑 Главное Фото"},
            {JanusLang::Chinese, "👑 推荐主图"},
            {JanusLang::Japanese, "👑 優先マスター画像"},
            {JanusLang::Korean, "👑 기본 마스터 사진"},
            {JanusLang::Romanian, "👑 Poza Principală Preferată"},
            {JanusLang::Portuguese, "👑 Foto Principal Preferida"}
        }},
        {"HEADER_MASTER", {
            {JanusLang::English, "👑 MASTER"},
            {JanusLang::Italian, "👑 MASTER"},
            {JanusLang::Spanish, "👑 MASTER"},
            {JanusLang::French, "👑 MASTER"},
            {JanusLang::German, "👑 MASTER"},
            {JanusLang::Russian, "👑 МАСТЕР"},
            {JanusLang::Chinese, "👑 主图"},
            {JanusLang::Japanese, "👑 マスター"},
            {JanusLang::Korean, "👑 마스터"},
            {JanusLang::Arabic, "👑 رئيسي"},
            {JanusLang::Romanian, "👑 PRINCIPAL"},
            {JanusLang::Portuguese, "👑 PRINCIPAL"}
        }},
        {"HEADER_DUP", {
            {JanusLang::English, "📋 DUPLICATE"},
            {JanusLang::Italian, "📋 DUPLICATO"},
            {JanusLang::Spanish, "📋 DUPLICADO"},
            {JanusLang::French, "📋 DOUBLON"},
            {JanusLang::German, "📋 DUPLIKAT"},
            {JanusLang::Russian, "📋 ДУБЛИКАТ"},
            {JanusLang::Chinese, "📋 重复项"},
            {JanusLang::Japanese, "📋 重複"},
            {JanusLang::Korean, "📋 중복"},
            {JanusLang::Arabic, "📋 مكرر"},
            {JanusLang::Romanian, "📋 DUPLICAT"},
            {JanusLang::Portuguese, "📋 DUPLICADA"}
        }},
        {"FILTER_GROUP_BOX", {
            {JanusLang::English, "🔍 Smart Selection & Batch Actions"},
            {JanusLang::Italian, "🔍 Selezione Intelligente & Azioni di Massa"},
            {JanusLang::Spanish, "🔍 Selección Inteligente y Acciones Masivas"},
            {JanusLang::French, "🔍 Sélection Intelligente et Actions Groupées"},
            {JanusLang::German, "🔍 Intelligente Auswahl & Stapelaktionen"},
            {JanusLang::Russian, "🔍 Умный Выбор и Массовые Действия"},
            {JanusLang::Chinese, "🔍 智能选择与批量操作"},
            {JanusLang::Japanese, "🔍 スマート選択と一括操作"},
            {JanusLang::Korean, "🔍 스마트 선택 및 일괄 작업"},
            {JanusLang::Arabic, "🔍 التحديد الذكي والإجراءات الجماعية"},
            {JanusLang::Romanian, "🔍 Selecție Inteligentă și Acțiuni în Lot"},
            {JanusLang::Portuguese, "🔍 Seleção Inteligente e Ações em Lote"}
        }}
    };

    auto it = dict.find(key);
    if (it != dict.end()) {
        auto lang_it = it->second.find(lang);
        if (lang_it != it->second.end()) return lang_it->second;
        auto en_it = it->second.find(JanusLang::English);
        if (en_it != it->second.end()) return en_it->second;
    }
    return key;
}

QString Janusi18n::tooltip(const QString &key) {
    JanusLang lang = get_effective_language();

    static const std::map<QString, std::map<JanusLang, QString>> dict = {
        {"ADD_DIR", {
            {JanusLang::English, "Select target directory to scan for duplicate photos"},
            {JanusLang::Italian, "Seleziona la cartella da analizzare alla ricerca di foto duplicate"},
            {JanusLang::Spanish, "Seleccionar carpeta de destino para buscar fotos duplicadas"},
            {JanusLang::French, "Sélectionner le dossier cible pour chercher les doublons"},
            {JanusLang::German, "Zielordner zum Scannen nach duplizierten Fotos auswählen"},
            {JanusLang::Russian, "Выберите папку для поиска дубликатов фотографий"},
            {JanusLang::Chinese, "选择要扫描重复照片的目标文件夹"},
            {JanusLang::Japanese, "重複写真を検索する対象フォルダを選択"},
            {JanusLang::Korean, "중복 사진을 검사할 대상 폴더 선택"},
            {JanusLang::Arabic, "حدد المجلد المستهدف للفحص عن الصور المكررة"},
            {JanusLang::Romanian, "Selectează folderul țintă pentru căutarea fotografiilor duplicate"},
            {JanusLang::Portuguese, "Selecionar pasta de destino para buscar fotos duplicadas"}
        }},
        {"CARD_LINK", {
            {JanusLang::English, "Convert this duplicate file into a hard link pointing to the Master photo"},
            {JanusLang::Italian, "Trasforma questo file duplicato in un Hard Link al file Master"},
            {JanusLang::Spanish, "Convertir este archivo duplicado en un enlace duro a la foto Master"},
            {JanusLang::French, "Convertir ce doublon en lien physique vers la photo Master"},
            {JanusLang::German, "Dieses Duplikat in einen Hardlink auf das Master-Foto umwandeln"},
            {JanusLang::Russian, "Преобразовать дубликат в жесткую ссылку на Главное фото"},
            {JanusLang::Chinese, "将此重复文件转换为指向主图的硬链接"},
            {JanusLang::Japanese, "この重複ファイルをマスター画像へのハードリンクに変換"},
            {JanusLang::Korean, "이 중복 파일을 마스터 사진을 가리키는 하드 링크로 변환"},
            {JanusLang::Arabic, "تحويل هذا الملف المكرر إلى رابط صلب يشير إلى الصورة الرئيسية"}
        }},
        {"CARD_DEL", {
            {JanusLang::English, "Permanently delete this duplicate photo from disk"},
            {JanusLang::Italian, "Elimina definitivamente questa foto duplicata dal disco"},
            {JanusLang::Spanish, "Eliminar permanentemente esta foto duplicada del disco"},
            {JanusLang::French, "Supprimer définitivement cette photo en double du disque"},
            {JanusLang::German, "Dieses duplizierte Foto dauerhaft von der Festplatte löschen"},
            {JanusLang::Russian, "Навсегда удалить это дубликатное фото с диска"},
            {JanusLang::Chinese, "从磁盘中永久删除此重复照片"},
            {JanusLang::Japanese, "この重複写真をディスクから永久に削除"},
            {JanusLang::Korean, "이 중복 사진을 디스크에서 영구 삭제"},
            {JanusLang::Arabic, "حذف هذه الصورة المكررة نهائياً من القرص"}
        }},
        {"CARD_MASTER", {
            {JanusLang::English, "Set this photo as the primary Master for this duplicate group"},
            {JanusLang::Italian, "Imposta questa foto come Master primario del gruppo"},
            {JanusLang::Spanish, "Establecer esta foto como Master principal de este grupo"},
            {JanusLang::French, "Définir cette photo comme Master principal du groupe"},
            {JanusLang::German, "Dieses Foto als primären Master dieser Gruppe festlegen"},
            {JanusLang::Russian, "Сделать это фото главным для этой группы"},
            {JanusLang::Chinese, "将此照片设置为该重复组的主图"},
            {JanusLang::Japanese, "この写真をこの重複グループのメインマスターに設定"},
            {JanusLang::Korean, "이 사진을 해당 중복 그룹의 기본 마스터로 설정"},
            {JanusLang::Arabic, "تعيين هذه الصورة كصورة رئيسية لهذه المجموعة المكررة"}
        }},
        {"SMART_SELECT", {
            {JanusLang::English, "Automatically check duplicates sharing the exact same filename as the Master"},
            {JanusLang::Italian, "Seleziona automaticamente i duplicati che condividono lo stesso nome file del Master"},
            {JanusLang::Spanish, "Seleccionar automáticamente duplicados con el mismo nombre que el Master"},
            {JanusLang::French, "Cocher automatiquement les doublons ayant le même nom que le Master"},
            {JanusLang::German, "Automatisch Duplikate mit demselben Dateinamen wie der Master auswählen"},
            {JanusLang::Russian, "Автоматически выбрать дубликаты с тем же именем, что и Мастер"},
            {JanusLang::Chinese, "自动勾选与主图文件名完全相同的重复项"},
            {JanusLang::Japanese, "マスターと完全一致するファイル名の重複を自動選択"},
            {JanusLang::Korean, "마스터와 정확히 동일한 파일명을 가진 중복 항목 자동 선택"},
            {JanusLang::Arabic, "تحديد المكررات التي تشترك في نفس اسم الملف بالضبط تلقائياً"}
        }}
    };

    auto it = dict.find(key);
    if (it != dict.end()) {
        auto lang_it = it->second.find(lang);
        if (lang_it != it->second.end()) return lang_it->second;
    }
    return key;
}

/* --- LanguageDialogC --- */
LanguageDialogC::LanguageDialogC(QWidget *parent) : QDialog(parent) {
    setWindowTitle(Janusi18n::tr("MENU_LANGUAGE"));
    resize(360, 220);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setSpacing(14);

    chk_use_system = new QCheckBox(Janusi18n::tr("USE_SYSTEM_LANG"), this);
    chk_use_system->setChecked(Janusi18n::use_system_lang);
    layout->addWidget(chk_use_system);

    QHBoxLayout *combo_layout = new QHBoxLayout();
    QLabel *lbl_combo = new QLabel(Janusi18n::tr("MENU_LANGUAGE"), this);
    combo_lang = new QComboBox(this);
    
    /* 12 Languages with Native Embedded QIcon Flags (Full Windows & Linux PNG Rendering) */
    combo_lang->setIconSize(QSize(22, 14));
    combo_lang->addItem(get_flag_icon("gb"), "English", (int)JanusLang::English);
    combo_lang->addItem(get_flag_icon("it"), "Italiano", (int)JanusLang::Italian);
    combo_lang->addItem(get_flag_icon("es"), "Español", (int)JanusLang::Spanish);
    combo_lang->addItem(get_flag_icon("fr"), "Français", (int)JanusLang::French);
    combo_lang->addItem(get_flag_icon("de"), "Deutsch", (int)JanusLang::German);
    combo_lang->addItem(get_flag_icon("ru"), "Русский", (int)JanusLang::Russian);
    combo_lang->addItem(get_flag_icon("cn"), "中文", (int)JanusLang::Chinese);
    combo_lang->addItem(get_flag_icon("jp"), "日本語", (int)JanusLang::Japanese);
    combo_lang->addItem(get_flag_icon("kr"), "한국어", (int)JanusLang::Korean);
    combo_lang->addItem(get_flag_icon("sa"), "العربية", (int)JanusLang::Arabic);
    combo_lang->addItem(get_flag_icon("ro"), "Română", (int)JanusLang::Romanian);
    combo_lang->addItem(get_flag_icon("pt"), "Português", (int)JanusLang::Portuguese);

    int cur_idx = combo_lang->findData((int)Janusi18n::current_lang);
    if (cur_idx != -1) combo_lang->setCurrentIndex(cur_idx);

    combo_lang->setEnabled(!Janusi18n::use_system_lang);
    connect(chk_use_system, &QCheckBox::toggled, this, [this](bool checked) {
        combo_lang->setEnabled(!checked);
    });

    combo_layout->addWidget(lbl_combo);
    combo_layout->addWidget(combo_lang, 1);
    layout->addLayout(combo_layout);

    QHBoxLayout *btn_layout = new QHBoxLayout();
    QPushButton *btn_ok = new QPushButton("OK", this);
    btn_ok->setStyleSheet("background-color: #0f172a; color: white; font-weight: bold; padding: 6px 18px; border-radius: 6px;");
    connect(btn_ok, &QPushButton::clicked, this, &QDialog::accept);

    QPushButton *btn_cancel = new QPushButton(Janusi18n::tr("BTN_STOP"), this);
    connect(btn_cancel, &QPushButton::clicked, this, &QDialog::reject);

    btn_layout->addStretch();
    btn_layout->addWidget(btn_ok);
    btn_layout->addWidget(btn_cancel);
    layout->addLayout(btn_layout);
}

/* --- PhotoCardWidgetC --- */
PhotoCardWidgetC::PhotoCardWidgetC(const JanusFileInfo &info, bool master, const std::string &master_path, size_t index, QWidget *parent)
    : QFrame(parent), file_info(info), is_master(master), master_filepath(master_path), card_index(index) {

    setFixedSize(220, 340);
    update_card_style();

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(3);

    /* 1. Badge Header */
    QHBoxLayout *badge_layout = new QHBoxLayout();
    QLabel *lbl_type_badge = new QLabel(this);
    lbl_type_badge->setStyleSheet("font-weight: bold; font-size: 10px; padding: 2px 6px; border-radius: 4px;");

    if (is_master) {
        lbl_type_badge->setText(Janusi18n::tr("HEADER_MASTER"));
        lbl_type_badge->setStyleSheet(lbl_type_badge->styleSheet() + "background-color: #22c55e; color: white;");
    } else {
        lbl_type_badge->setText(Janusi18n::tr("HEADER_DUP"));
        lbl_type_badge->setStyleSheet(lbl_type_badge->styleSheet() + "background-color: #ef4444; color: white;");
    }
    badge_layout->addWidget(lbl_type_badge);

    if (file_info.nlink > 1) {
        QLabel *lbl_link_badge = new QLabel(QString("🔗 LINK (%1)").arg(file_info.nlink), this);
        lbl_link_badge->setStyleSheet("background-color: #3b82f6; color: white; font-weight: bold; font-size: 10px; padding: 2px 6px; border-radius: 4px;");
        badge_layout->addWidget(lbl_link_badge);
    }
    badge_layout->addStretch();

    if (!is_master) {
        chk_select = new QCheckBox(this);
        chk_select->setStyleSheet("QCheckBox::indicator { width: 16px; height: 16px; }");
        connect(chk_select, &QCheckBox::toggled, this, [this](bool) {
            update_card_style();
        });
        badge_layout->addWidget(chk_select);
    }
    layout->addLayout(badge_layout);

    /* 2. Thumbnail Placeholder */
    lbl_img = new QLabel(this);
    lbl_img->setFixedSize(204, 120);
    lbl_img->setAlignment(Qt::AlignCenter);
    lbl_img->setText("📷 ...");
    lbl_img->setStyleSheet("background-color: #e2e8f0; color: #64748b; font-size: 11px; border-radius: 4px;");
    layout->addWidget(lbl_img);

    /* 3. Filename Header */
    QLabel *lbl_filename = new QLabel(QString::fromStdString(file_info.filename), this);
    lbl_filename->setFont(QFont("Sans-serif", 9, QFont::Bold));
    lbl_filename->setToolTip(QString::fromStdString(file_info.filepath));
    lbl_filename->setStyleSheet("color: #0f172a;");
    layout->addWidget(lbl_filename);

    /* 4. Meta Info Label */
    lbl_meta = new QLabel("...", this);
    lbl_meta->setStyleSheet("color: #64748b; font-size: 10px;");
    layout->addWidget(lbl_meta);

    /* 5. Full Filepath Label */
    lbl_filepath = new QLabel(QString::fromStdString(file_info.filepath), this);
    lbl_filepath->setStyleSheet("color: #64748b; font-size: 9px; line-height: 1.1;");
    lbl_filepath->setToolTip(QString::fromStdString(file_info.filepath));
    lbl_filepath->setWordWrap(true);
    lbl_filepath->setFixedHeight(32);
    layout->addWidget(lbl_filepath);

    /* 6. Card Action Buttons */
    if (!is_master) {
        QHBoxLayout *btn_row = new QHBoxLayout();
        btn_row->setSpacing(4);

        btn_link = new QPushButton(Janusi18n::tr("BTN_CARD_LINK"), this);
        btn_link->setToolTip(Janusi18n::tooltip("CARD_LINK"));
        btn_link->setStyleSheet("background-color: #3b82f6; color: white; font-weight: bold; font-size: 10px; border-radius: 4px; padding: 4px;");
        connect(btn_link, &QPushButton::clicked, this, [this]() {
            emit linkClicked(card_index);
        });

        btn_del = new QPushButton(Janusi18n::tr("BTN_CARD_DEL"), this);
        btn_del->setToolTip(Janusi18n::tooltip("CARD_DEL"));
        btn_del->setStyleSheet("background-color: #ef4444; color: white; font-weight: bold; font-size: 10px; border-radius: 4px; padding: 4px;");
        connect(btn_del, &QPushButton::clicked, this, [this]() {
            emit deleteClicked(card_index);
        });

        btn_row->addWidget(btn_link);
        btn_row->addWidget(btn_del);
        layout->addLayout(btn_row);

        btn_make_master = new QPushButton(Janusi18n::tr("BTN_CARD_MASTER"), this);
        btn_make_master->setToolTip(Janusi18n::tooltip("CARD_MASTER"));
        btn_make_master->setStyleSheet("background-color: #e2e8f0; color: #334155; font-size: 10px; border-radius: 4px; padding: 3px; border: none;");
        connect(btn_make_master, &QPushButton::clicked, this, [this]() {
            emit makeMasterClicked(card_index);
        });
        layout->addWidget(btn_make_master);
    } else {
        QLabel *lbl_master_footer = new QLabel(Janusi18n::tr("MASTER_FOOTER"), this);
        lbl_master_footer->setAlignment(Qt::AlignCenter);
        lbl_master_footer->setStyleSheet("color: #16a34a; font-weight: bold; font-size: 10px; padding: 6px; background-color: #dcfce7; border-radius: 4px;");
        layout->addWidget(lbl_master_footer);
    }
}

void PhotoCardWidgetC::retranslate_ui() {
    if (btn_link) {
        btn_link->setText(Janusi18n::tr("BTN_CARD_LINK"));
        btn_link->setToolTip(Janusi18n::tooltip("CARD_LINK"));
    }
    if (btn_del) {
        btn_del->setText(Janusi18n::tr("BTN_CARD_DEL"));
        btn_del->setToolTip(Janusi18n::tooltip("CARD_DEL"));
    }
    if (btn_make_master) {
        btn_make_master->setText(Janusi18n::tr("BTN_CARD_MASTER"));
        btn_make_master->setToolTip(Janusi18n::tooltip("CARD_MASTER"));
    }
}

void PhotoCardWidgetC::load_thumbnail_lazy() {
    if (thumbnail_loaded) return;
    thumbnail_loaded = true;

    QImageReader reader(QString::fromStdString(file_info.filepath));
    reader.setAutoTransform(true);
    QSize origSize = reader.size();
    if (origSize.isValid()) {
        file_info.width = origSize.width();
        file_info.height = origSize.height();
        file_info.format = reader.format().toUpper().toStdString();
        reader.setScaledSize(origSize.scaled(204, 120, Qt::KeepAspectRatio));
    }
    QImage img = reader.read();
    if (!img.isNull()) {
        lbl_img->setPixmap(QPixmap::fromImage(img));
    } else {
        lbl_img->setText("⚠️ N/A");
    }

    if (lbl_meta) {
        double size_mb = (double)file_info.file_size / (1024.0 * 1024.0);
        lbl_meta->setText(QString("%1x%2 • %3 MB • %4")
                              .arg(file_info.width)
                              .arg(file_info.height)
                              .arg(size_mb, 0, 'f', 2)
                              .arg(QString::fromStdString(file_info.format)));
    }
}

bool PhotoCardWidgetC::is_card_selected() const {
    return chk_select && chk_select->isChecked();
}

void PhotoCardWidgetC::set_selected(bool sel) {
    if (!is_master && chk_select) {
        chk_select->setChecked(sel);
        update_card_style();
    }
}

void PhotoCardWidgetC::update_card_style() {
    if (is_master) {
        setStyleSheet("PhotoCardWidgetC { background-color: #f0fdf4; border: 2px solid #22c55e; border-radius: 8px; }");
    } else if (is_card_selected()) {
        setStyleSheet("PhotoCardWidgetC { background-color: #eff6ff; border: 2px solid #3b82f6; border-radius: 8px; }");
    } else {
        setStyleSheet("PhotoCardWidgetC { background-color: #fef2f2; border: 1px solid #fca5a5; border-radius: 8px; }");
    }
}

/* --- DuplicateGroupRowWidgetC --- */
DuplicateGroupRowWidgetC::DuplicateGroupRowWidgetC(const JanusDuplicateGroup &grp, QWidget *parent)
    : QFrame(parent), group(grp) {

    setFrameShape(QFrame::StyledPanel);
    setStyleSheet("DuplicateGroupRowWidgetC { background-color: #ffffff; border: 1px solid #e2e8f0; border-radius: 10px; margin-bottom: 8px; }");

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 8, 10, 8);
    layout->setSpacing(6);

    QHBoxLayout *header_layout = new QHBoxLayout();

    uint64_t wasted_bytes = 0;
    for (size_t i = 1; i < group.files.size(); i++) {
        wasted_bytes += group.files[i].file_size;
    }
    double wasted_mb = (double)wasted_bytes / (1024.0 * 1024.0);

    QString title = QString("Group #%1 — %2 identical photos (Wasted space: %3 MB)")
                        .arg(group.group_id)
                        .arg(group.files.size())
                        .arg(wasted_mb, 0, 'f', 2);
    lbl_title = new QLabel(title, this);
    lbl_title->setFont(QFont("Sans-serif", 10, QFont::Bold));
    lbl_title->setStyleSheet("color: #1e293b;");
    header_layout->addWidget(lbl_title);
    header_layout->addStretch();

    btn_link_all = new QPushButton(Janusi18n::tr("BTN_ROW_LINK_ALL"), this);
    btn_link_all->setStyleSheet("background-color: #2563eb; color: white; font-weight: bold; font-size: 11px; border-radius: 6px; padding: 5px 10px;");
    connect(btn_link_all, &QPushButton::clicked, this, &DuplicateGroupRowWidgetC::on_group_link_all);

    btn_del_all = new QPushButton(Janusi18n::tr("BTN_ROW_DEL_ALL"), this);
    btn_del_all->setStyleSheet("background-color: #dc2626; color: white; font-weight: bold; font-size: 11px; border-radius: 6px; padding: 5px 10px;");
    connect(btn_del_all, &QPushButton::clicked, this, &DuplicateGroupRowWidgetC::on_group_delete_all);

    header_layout->addWidget(btn_link_all);
    header_layout->addWidget(btn_del_all);
    layout->addLayout(header_layout);

    QScrollArea *cards_scroll = new QScrollArea(this);
    cards_scroll->setWidgetResizable(true);
    cards_scroll->setFixedHeight(360);
    cards_scroll->setFrameShape(QFrame::NoFrame);
    cards_scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    cards_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    cards_container = new QWidget(cards_scroll);
    cards_layout = new QHBoxLayout(cards_container);
    cards_layout->setContentsMargins(4, 4, 4, 4);
    cards_layout->setSpacing(10);

    rebuild_cards();

    cards_scroll->setWidget(cards_container);
    layout->addWidget(cards_scroll);
}

void DuplicateGroupRowWidgetC::retranslate_ui() {
    if (btn_link_all) btn_link_all->setText(Janusi18n::tr("BTN_ROW_LINK_ALL"));
    if (btn_del_all) btn_del_all->setText(Janusi18n::tr("BTN_ROW_DEL_ALL"));
    for (auto *c : card_widgets) {
        c->retranslate_ui();
    }
}

void DuplicateGroupRowWidgetC::rebuild_cards() {
    QLayoutItem *child;
    while ((child = cards_layout->takeAt(0)) != nullptr) {
        if (child->widget()) {
            child->widget()->deleteLater();
        }
        delete child;
    }
    card_widgets.clear();

    std::string master_path = group.master_file().filepath;

    for (size_t i = 0; i < group.files.size(); i++) {
        PhotoCardWidgetC *card = new PhotoCardWidgetC(group.files[i], (i == 0), master_path, i, cards_container);
        cards_layout->addWidget(card);
        card_widgets.push_back(card);

        connect(card, &PhotoCardWidgetC::linkClicked, this, &DuplicateGroupRowWidgetC::on_card_link);
        connect(card, &PhotoCardWidgetC::deleteClicked, this, &DuplicateGroupRowWidgetC::on_card_delete);
        connect(card, &PhotoCardWidgetC::makeMasterClicked, this, &DuplicateGroupRowWidgetC::on_card_make_master);
    }
    cards_layout->addStretch();
}

void DuplicateGroupRowWidgetC::on_card_link(size_t index) {
    if (index >= group.files.size() || index == 0) return;
    std::string master_path = group.master_file().filepath;
    std::string dup_path = group.files[index].filepath;
    std::string msg;

    if (janus_create_hard_link(master_path, dup_path, msg)) {
        QMessageBox::information(this, "Link", QString("Hard Link created:\n%1").arg(QString::fromStdString(dup_path)));
        group.files[index].nlink++;
        rebuild_cards();
    } else {
        QMessageBox::critical(this, "Error", QString("Failed to create Hard Link:\n%1").arg(QString::fromStdString(msg)));
    }
}

void DuplicateGroupRowWidgetC::on_card_delete(size_t index) {
    if (index >= group.files.size() || index == 0) return;
    std::string dup_path = group.files[index].filepath;

    auto res = QMessageBox::question(this, "Delete",
                                     QString("Permanently delete duplicate file?\n\n%1").arg(QString::fromStdString(dup_path)),
                                     QMessageBox::Yes | QMessageBox::No);

    if (res == QMessageBox::Yes) {
        std::string msg;
        if (janus_delete_file(dup_path, true, msg)) {
            QMessageBox::information(this, "Deleted", "File deleted successfully!");
            card_widgets[index]->setEnabled(false);
            card_widgets[index]->setStyleSheet("PhotoCardWidgetC { background-color: #f3f4f6; opacity: 0.5; border: 1px dashed #9ca3af; }");
        } else {
            QMessageBox::critical(this, "Error", QString("Failed to delete file:\n%1").arg(QString::fromStdString(msg)));
        }
    }
}

void DuplicateGroupRowWidgetC::on_card_make_master(size_t index) {
    if (index >= group.files.size() || index == 0) return;
    std::swap(group.files[0], group.files[index]);
    rebuild_cards();
}

void DuplicateGroupRowWidgetC::on_group_link_all() {
    if (group.files.size() < 2) return;
    std::string master_path = group.master_file().filepath;
    int count = 0;

    for (size_t i = 1; i < group.files.size(); i++) {
        std::string dup_path = group.files[i].filepath;
        std::string msg;
        if (janus_create_hard_link(master_path, dup_path, msg)) {
            count++;
            group.files[i].nlink++;
        }
    }

    QMessageBox::information(this, "Links Created", QString("Created **%1 links** for Group #%2!").arg(count).arg(group.group_id));
    rebuild_cards();
}

void DuplicateGroupRowWidgetC::on_group_delete_all() {
    if (group.files.size() < 2) return;

    auto res = QMessageBox::question(this, "Delete Group",
                                     QString("Delete all %1 duplicates for Group #%2? (Master will be kept)")
                                         .arg(group.files.size() - 1)
                                         .arg(group.group_id),
                                     QMessageBox::Yes | QMessageBox::No);

    if (res == QMessageBox::Yes) {
        int count = 0;
        for (size_t i = 1; i < group.files.size(); i++) {
            std::string dup_path = group.files[i].filepath;
            std::string msg;
            if (janus_delete_file(dup_path, true, msg)) {
                count++;
                if (i < card_widgets.size()) {
                    card_widgets[i]->setEnabled(false);
                    card_widgets[i]->setStyleSheet("PhotoCardWidgetC { background-color: #f3f4f6; opacity: 0.5; border: 1px dashed #9ca3af; }");
                }
            }
        }
        QMessageBox::information(this, "Deleted", QString("Deleted **%1 duplicates**.").arg(count));
    }
}

int DuplicateGroupRowWidgetC::select_same_filename_duplicates() {
    int count = 0;
    if (group.files.size() < 2) return 0;
    QString master_name = QString::fromStdString(group.master_file().filename).toLower();

    for (size_t i = 1; i < card_widgets.size(); i++) {
        QString dup_name = QString::fromStdString(card_widgets[i]->file_info.filename).toLower();
        if (dup_name == master_name) {
            card_widgets[i]->set_selected(true);
            count++;
        } else {
            card_widgets[i]->set_selected(false);
        }
    }
    return count;
}

void DuplicateGroupRowWidgetC::set_all_selection(bool selected) {
    for (size_t i = 1; i < card_widgets.size(); i++) {
        card_widgets[i]->set_selected(selected);
    }
}

/* --- MainWindowC --- */
MainWindowC::MainWindowC(const QString &log_path, QWidget *parent)
    : QMainWindow(parent), log_file_path(log_path) {

    Janusi18n::init();

    setWindowTitle(QString("Janus C++ Native — Duplicate Photo Finder v%1").arg(JANUS_VERSION));
    resize(1240, 860);

    /* --- RIGHT-ALIGNED MENUBAR (Settings ⚙️ and ? Help) --- */
    menu_bar = new QMenuBar(this);

    QWidget *right_corner_widget = new QWidget(menu_bar);
    QHBoxLayout *right_layout = new QHBoxLayout(right_corner_widget);
    right_layout->setContentsMargins(0, 0, 8, 0);
    right_layout->setSpacing(6);

    btn_menu_settings = new QPushButton("⚙️ " + Janusi18n::tr("MENU_SETTINGS"), right_corner_widget);
    btn_menu_settings->setFlat(true);
    btn_menu_settings->setCursor(Qt::PointingHandCursor);
    btn_menu_settings->setStyleSheet(
        "QPushButton { border: none; padding: 4px 10px; font-weight: bold; background: transparent; }"
        "QPushButton:hover { background-color: rgba(148, 163, 184, 0.25); border-radius: 4px; }"
    );

    settings_menu = new QMenu(btn_menu_settings);
    act_language = settings_menu->addAction("🌐 " + Janusi18n::tr("MENU_LANGUAGE"));
    connect(act_language, &QAction::triggered, this, &MainWindowC::show_language_dialog);
    btn_menu_settings->setMenu(settings_menu);

    btn_menu_help = new QPushButton("?", right_corner_widget);
    btn_menu_help->setFlat(true);
    btn_menu_help->setCursor(Qt::PointingHandCursor);
    btn_menu_help->setToolTip(Janusi18n::tr("MENU_ABOUT"));
    btn_menu_help->setStyleSheet(
        "QPushButton { border: 1px solid rgba(148, 163, 184, 0.4); border-radius: 11px; padding: 2px 7px; font-weight: bold; font-size: 11px; background: transparent; }"
        "QPushButton:hover { background-color: rgba(148, 163, 184, 0.25); }"
    );
    connect(btn_menu_help, &QPushButton::clicked, this, &MainWindowC::show_about_dialog);

    right_layout->addWidget(btn_menu_settings);
    right_layout->addWidget(btn_menu_help);

    menu_bar->setCornerWidget(right_corner_widget, Qt::TopRightCorner);
    setMenuBar(menu_bar);

    QWidget *central = new QWidget(this);
    setCentralWidget(central);

    QVBoxLayout *main_layout = new QVBoxLayout(central);
    main_layout->setContentsMargins(15, 15, 15, 15);
    main_layout->setSpacing(12);

    /* 1. Config Box */
    ctrl_box = new QGroupBox(Janusi18n::tr("CFG_TITLE"), this);
    QVBoxLayout *ctrl_layout = new QVBoxLayout(ctrl_box);

    QHBoxLayout *dir_layout = new QHBoxLayout();
    lbl_directories = new QLabel(Janusi18n::tr("NO_DIR"), this);
    lbl_directories->setStyleSheet("background-color: #f1f5f9; padding: 6px 10px; border-radius: 6px; color: #334155;");

    btn_add_dir = new QPushButton(Janusi18n::tr("ADD_DIR"), this);
    btn_add_dir->setToolTip(Janusi18n::tooltip("ADD_DIR"));
    btn_add_dir->setStyleSheet("background-color: #0f172a; color: white; font-weight: bold; border-radius: 6px; padding: 6px 12px;");
    connect(btn_add_dir, &QPushButton::clicked, this, &MainWindowC::select_directory);

    btn_clear_dirs = new QPushButton(Janusi18n::tr("CLEAR_DIRS"), this);
    connect(btn_clear_dirs, &QPushButton::clicked, this, &MainWindowC::clear_directories);

    dir_layout->addWidget(lbl_directories, 1);
    dir_layout->addWidget(btn_add_dir);
    dir_layout->addWidget(btn_clear_dirs);
    ctrl_layout->addLayout(dir_layout);

    /* Radio Mode Buttons */
    QHBoxLayout *mode_layout = new QHBoxLayout();
    rad_exact = new QRadioButton(Janusi18n::tr("MODE_EXACT"), this);
    rad_exact->setChecked(true);
    rad_perceptual = new QRadioButton(Janusi18n::tr("MODE_PERCEPTUAL"), this);
    mode_layout->addWidget(rad_exact);
    mode_layout->addWidget(rad_perceptual);
    mode_layout->addStretch();
    ctrl_layout->addLayout(mode_layout);

    /* Perceptual Similarity Threshold Slider (0 to 15) */
    QHBoxLayout *threshold_layout = new QHBoxLayout();
    lbl_threshold_title = new QLabel(Janusi18n::tr("THRESHOLD_TITLE"), this);
    lbl_threshold_title->setStyleSheet("color: #475569; font-weight: bold; margin-left: 20px;");
    lbl_threshold_title->setEnabled(false);

    slider_threshold = new QSlider(Qt::Horizontal, this);
    slider_threshold->setRange(0, 15);
    slider_threshold->setValue(4);
    slider_threshold->setFixedWidth(180);
    slider_threshold->setEnabled(false);
    slider_threshold->setToolTip("Bit distance threshold for dHash (0=Strict, 4=Default Standard, 10=High Tolerance)");

    lbl_threshold_val = new QLabel("4 (Standard / Default)", this);
    lbl_threshold_val->setStyleSheet("color: #2563eb; font-weight: bold;");
    lbl_threshold_val->setEnabled(false);

    auto update_threshold_label = [this](int val) {
        QString desc;
        if (val == 0) desc = "0 (Exact Hash / Ultra Strict)";
        else if (val <= 4) desc = QString("%1 (Standard / Recommended)").arg(val);
        else if (val <= 8) desc = QString("%1 (Medium Tolerance)").arg(val);
        else desc = QString("%1 (High Tolerance)").arg(val);
        lbl_threshold_val->setText(desc);
    };

    connect(slider_threshold, &QSlider::valueChanged, this, update_threshold_label);

    chk_color_strict = new QCheckBox(Janusi18n::tr("COLOR_STRICT_TITLE"), this);
    chk_color_strict->setStyleSheet("color: #475569; font-weight: bold; margin-left: 20px;");
    chk_color_strict->setEnabled(false);
    chk_color_strict->setToolTip("When checked, prevents grouping Black & White / Grayscale photos together with Color photos");

    connect(rad_perceptual, &QRadioButton::toggled, this, [this](bool checked) {
        if (lbl_threshold_title) lbl_threshold_title->setEnabled(checked);
        if (slider_threshold) slider_threshold->setEnabled(checked);
        if (lbl_threshold_val) lbl_threshold_val->setEnabled(checked);
        if (chk_color_strict) chk_color_strict->setEnabled(checked);
    });

    threshold_layout->addWidget(lbl_threshold_title);
    threshold_layout->addWidget(slider_threshold);
    threshold_layout->addWidget(lbl_threshold_val);
    threshold_layout->addWidget(chk_color_strict);
    threshold_layout->addStretch();
    ctrl_layout->addLayout(threshold_layout);

    /* Start / Stop Buttons */
    QHBoxLayout *action_layout = new QHBoxLayout();
    btn_start = new QPushButton(Janusi18n::tr("BTN_START"), this);
    btn_start->setFont(QFont("Sans-serif", 11, QFont::Bold));
    btn_start->setStyleSheet("background-color: #16a34a; color: white; border-radius: 6px; padding: 10px 20px;");
    connect(btn_start, &QPushButton::clicked, this, &MainWindowC::start_scan);

    btn_stop = new QPushButton(Janusi18n::tr("BTN_STOP"), this);
    btn_stop->setEnabled(false);
    btn_stop->setStyleSheet("background-color: #dc2626; color: white; font-weight: bold; border-radius: 6px; padding: 10px 20px;");
    connect(btn_stop, &QPushButton::clicked, this, &MainWindowC::stop_scan);

    action_layout->addWidget(btn_start);
    action_layout->addWidget(btn_stop);
    action_layout->addStretch();
    ctrl_layout->addLayout(action_layout);

    main_layout->addWidget(ctrl_box);

    /* 2. Progress Tracker */
    progress_bar = new QProgressBar(this);
    progress_bar->setFormat("%p% - Ready");
    main_layout->addWidget(progress_bar);

    /* 3. Toolbar Smart Selection & Actions */
    filter_box = new QGroupBox(Janusi18n::tr("FILTER_GROUP_BOX"), this);
    QVBoxLayout *filter_layout = new QVBoxLayout(filter_box);

    QHBoxLayout *rule_row = new QHBoxLayout();
    btn_smart = new QPushButton(Janusi18n::tr("SMART_SELECT"), this);
    btn_smart->setToolTip(Janusi18n::tooltip("SMART_SELECT"));
    btn_smart->setStyleSheet("background-color: #8b5cf6; color: white; font-weight: bold; border-radius: 6px; padding: 6px 12px; font-size: 11px;");
    connect(btn_smart, &QPushButton::clicked, this, &MainWindowC::select_same_filename);

    btn_select_all = new QPushButton(Janusi18n::tr("SELECT_ALL"), this);
    btn_select_all->setStyleSheet("background-color: #475569; color: white; border-radius: 6px; padding: 6px 12px; font-size: 11px;");
    connect(btn_select_all, &QPushButton::clicked, this, &MainWindowC::select_all_duplicates);

    btn_deselect_all = new QPushButton(Janusi18n::tr("DESELECT_ALL"), this);
    btn_deselect_all->setStyleSheet("background-color: #94a3b8; color: white; border-radius: 6px; padding: 6px 12px; font-size: 11px;");
    connect(btn_deselect_all, &QPushButton::clicked, this, &MainWindowC::deselect_all);

    rule_row->addWidget(btn_smart);
    rule_row->addWidget(btn_select_all);
    rule_row->addWidget(btn_deselect_all);
    rule_row->addStretch();
    filter_layout->addLayout(rule_row);

    QHBoxLayout *action_row = new QHBoxLayout();
    lbl_stats = new QLabel(Janusi18n::tr("NO_RESULTS"), this);
    lbl_stats->setFont(QFont("Sans-serif", 10, QFont::Bold));
    lbl_stats->setStyleSheet("color: #334155;");

    btn_batch_link = new QPushButton(Janusi18n::tr("LINK_SELECTED"), this);
    btn_batch_link->setStyleSheet("background-color: #2563eb; color: white; font-weight: bold; border-radius: 6px; padding: 6px 14px;");
    connect(btn_batch_link, &QPushButton::clicked, this, &MainWindowC::batch_link_selected);

    btn_batch_del = new QPushButton(Janusi18n::tr("DELETE_SELECTED"), this);
    btn_batch_del->setStyleSheet("background-color: #dc2626; color: white; font-weight: bold; border-radius: 6px; padding: 6px 14px;");
    connect(btn_batch_del, &QPushButton::clicked, this, &MainWindowC::batch_delete_selected);

    action_row->addWidget(lbl_stats);
    action_row->addStretch();
    action_row->addWidget(btn_batch_link);
    action_row->addWidget(btn_batch_del);
    filter_layout->addLayout(action_row);

    main_layout->addWidget(filter_box);

    /* 4. Report Grid Scroll Area */
    scroll_area = new QScrollArea(this);
    scroll_area->setWidgetResizable(true);
    scroll_area->setFrameShape(QFrame::NoFrame);

    QWidget *rows_container = new QWidget(scroll_area);
    rows_layout = new QVBoxLayout(rows_container);
    rows_layout->setContentsMargins(0, 0, 0, 0);
    rows_layout->setSpacing(10);
    rows_layout->addStretch();

    scroll_area->setWidget(rows_container);
    main_layout->addWidget(scroll_area, 1);

    connect(scroll_area->verticalScrollBar(), &QScrollBar::valueChanged, this, &MainWindowC::update_visible_thumbnails);

    /* 5. Status Bar */
    setStatusBar(new QStatusBar(this));
    QString status_msg = QString("Janus C++ v%1 — Ready.").arg(JANUS_VERSION);
    if (!log_file_path.isEmpty()) {
        status_msg += QString(" [📄 LOG: %1]").arg(log_file_path);
    }
    statusBar()->showMessage(status_msg);
}

void MainWindowC::show_language_dialog() {
    LanguageDialogC dlg(this);
    if (dlg.exec() == QDialog::Accepted) {
        bool use_system = dlg.chk_use_system->isChecked();
        JanusLang selected = (JanusLang)dlg.combo_lang->currentData().toInt();
        Janusi18n::set_language(selected, use_system);
        retranslate_ui();
    }
}

void MainWindowC::show_about_dialog() {
    QString about_html = QString(
        "<h2>Janus Duplicate Photo Finder C++</h2>"
        "<p><b>Version:</b> v%1</p>"
        "<p><b>Author:</b> %2</p>"
        "<p><b>Date:</b> 2026-07-24</p>"
        "<p><b>License:</b> MIT License</p>"
        "<p><b>Repository:</b> <a href=\"https://codeberg.org/leocorx/janus\">https://codeberg.org/leocorx/janus</a></p>"
        "<hr>"
        "<p>High-performance native C++20 / Qt6 duplicate photo finder featuring multi-stage 8KB header sampling, "
        "lazy on-the-fly thumbnail rendering, and 1-click NTFS/ext4 hard linking.</p>"
    ).arg(JANUS_VERSION).arg("Leonardo Corato (<a href=\"https://www.vdp.it\">VDP Group</a>)");

    QMessageBox::about(this, Janusi18n::tr("MENU_ABOUT"), about_html);
}

void MainWindowC::retranslate_ui() {
    setWindowTitle(QString("Janus C++ Native — Duplicate Photo Finder v%1").arg(JANUS_VERSION));
    if (lbl_stats && (lbl_stats->text().startsWith("Janus C++") || lbl_stats->text().isEmpty())) {
        lbl_stats->setText(QString("Janus C++ v%1 — Ready.").arg(JANUS_VERSION));
    }

    if (btn_menu_settings) btn_menu_settings->setText("⚙️ " + Janusi18n::tr("MENU_SETTINGS"));
    if (act_language) act_language->setText("🌐 " + Janusi18n::tr("MENU_LANGUAGE"));
    if (btn_menu_help) btn_menu_help->setToolTip(Janusi18n::tr("MENU_ABOUT"));

    if (ctrl_box) ctrl_box->setTitle(Janusi18n::tr("CFG_TITLE"));
    if (btn_add_dir) {
        btn_add_dir->setText(Janusi18n::tr("ADD_DIR"));
        btn_add_dir->setToolTip(Janusi18n::tooltip("ADD_DIR"));
    }
    if (btn_clear_dirs) btn_clear_dirs->setText(Janusi18n::tr("CLEAR_DIRS"));
    if (selected_dirs.empty() && lbl_directories) lbl_directories->setText(Janusi18n::tr("NO_DIR"));

    if (rad_exact) rad_exact->setText(Janusi18n::tr("MODE_EXACT"));
    if (rad_perceptual) rad_perceptual->setText(Janusi18n::tr("MODE_PERCEPTUAL"));
    if (lbl_threshold_title) lbl_threshold_title->setText(Janusi18n::tr("THRESHOLD_TITLE"));
    if (chk_color_strict) chk_color_strict->setText(Janusi18n::tr("COLOR_STRICT_TITLE"));
    if (btn_start) btn_start->setText(Janusi18n::tr("BTN_START"));
    if (btn_stop) btn_stop->setText(Janusi18n::tr("BTN_STOP"));

    if (filter_box) filter_box->setTitle(Janusi18n::tr("FILTER_GROUP_BOX"));
    if (btn_smart) {
        btn_smart->setText(Janusi18n::tr("SMART_SELECT"));
        btn_smart->setToolTip(Janusi18n::tooltip("SMART_SELECT"));
    }
    if (btn_select_all) btn_select_all->setText(Janusi18n::tr("SELECT_ALL"));
    if (btn_deselect_all) btn_deselect_all->setText(Janusi18n::tr("DESELECT_ALL"));
    if (btn_batch_link) btn_batch_link->setText(Janusi18n::tr("LINK_SELECTED"));
    if (btn_batch_del) btn_batch_del->setText(Janusi18n::tr("DELETE_SELECTED"));

    for (auto *row : row_widgets) {
        row->retranslate_ui();
    }
}

void MainWindowC::select_directory() {
    QString dir = QFileDialog::getExistingDirectory(this, Janusi18n::tr("ADD_DIR"));
    if (!dir.isEmpty()) {
        std::string d = dir.toStdString();
        if (std::find(selected_dirs.begin(), selected_dirs.end(), d) == selected_dirs.end()) {
            selected_dirs.push_back(d);
            QString text;
            for (size_t i = 0; i < selected_dirs.size(); i++) {
                if (i > 0) text += " ; ";
                text += QString::fromStdString(selected_dirs[i]);
            }
            lbl_directories->setText(text);
        }
    }
}

void MainWindowC::clear_directories() {
    selected_dirs.clear();
    lbl_directories->setText(Janusi18n::tr("NO_DIR"));
}

void MainWindowC::start_scan() {
    if (selected_dirs.empty()) {
        QMessageBox::warning(this, "Warning", Janusi18n::tr("NO_DIR"));
        return;
    }

    btn_start->setEnabled(false);
    btn_stop->setEnabled(true);

    progress_bar->setRange(0, 0);
    progress_bar->setFormat("🔍 Phase 1: Indexing... [Files: 0 | Photos: 0]");
    statusBar()->showMessage("🔍 Phase 1: Indexing...");
    QCoreApplication::processEvents();

    if (scan_thread) {
        scan_thread->deleteLater();
    }

    scan_thread = new ScanWorkerThread();
    scan_thread->config.directories = selected_dirs;
    scan_thread->config.mode = rad_exact->isChecked() ? "exact" : "perceptual";
    scan_thread->config.similarity_threshold = slider_threshold ? slider_threshold->value() : 4;
    scan_thread->config.strict_color_match = chk_color_strict ? chk_color_strict->isChecked() : false;

    connect(scan_thread, &ScanWorkerThread::progressUpdated, this, [this](QString phase, int cur, int tot, QString msg) {
        if (tot == 0) {
            progress_bar->setRange(0, 0);
            progress_bar->setFormat(QString("[%1] %2").arg(phase).arg(msg));
        } else {
            progress_bar->setRange(0, 100);
            int pct = (cur * 100) / tot;
            progress_bar->setValue(pct);
            progress_bar->setFormat(QString("[%1] %2% (%3/%4) — %5").arg(phase).arg(pct).arg(cur).arg(tot).arg(msg));
        }
        statusBar()->showMessage(QString("[%1] %2").arg(phase).arg(msg));
    });

    connect(scan_thread, &ScanWorkerThread::finished, this, &MainWindowC::on_scan_finished);
    scan_thread->start();
}

void MainWindowC::update_ui_from_thread() {
}

void MainWindowC::stop_scan() {
    if (scan_thread) {
        scan_thread->terminate();
        btn_start->setEnabled(true);
        btn_stop->setEnabled(false);
        progress_bar->setRange(0, 100);
        progress_bar->setValue(0);
        progress_bar->setFormat("Scan cancelled.");
        statusBar()->showMessage("Scan cancelled.");
    }
}

void MainWindowC::on_scan_finished() {
    btn_start->setEnabled(true);
    btn_stop->setEnabled(false);

    for (auto *w : row_widgets) {
        w->deleteLater();
    }
    row_widgets.clear();

    pending_groups = scan_thread->result.groups;
    current_group_render_index = 0;

    double wasted_gb = (double)scan_thread->result.total_wasted_bytes / (1024.0 * 1024.0 * 1024.0);

    lbl_stats->setText(QString("Found %1 duplicate groups (%2 GB wasted)")
                        .arg(pending_groups.size())
                        .arg(wasted_gb, 0, 'f', 2));

    if (pending_groups.empty()) {
        progress_bar->setRange(0, 100);
        progress_bar->setValue(100);
        progress_bar->setFormat(QString("✅ [Complete] 0 duplicate groups (%1 files scanned)").arg(scan_thread->result.total_scanned_files));
        statusBar()->showMessage("✅ Scan complete. No duplicates found.");
        return;
    }

    progress_bar->setRange(0, 100);
    progress_bar->setValue(0);
    progress_bar->setFormat(QString("🖼️ Generating row 0 of %1 (0%%)...").arg(pending_groups.size()));
    statusBar()->showMessage(QString("🖼️ Generating row 0 of %1...").arg(pending_groups.size()));
    QCoreApplication::processEvents();

    render_next_group_batch();
}

void MainWindowC::render_next_group_batch() {
    size_t batch_size = 10;
    size_t end_index = std::min(current_group_render_index + batch_size, pending_groups.size());

    for (size_t i = current_group_render_index; i < end_index; i++) {
        DuplicateGroupRowWidgetC *row = new DuplicateGroupRowWidgetC(pending_groups[i], this);
        rows_layout->insertWidget(rows_layout->count() - 1, row);
        row_widgets.push_back(row);
    }

    current_group_render_index = end_index;
    update_visible_thumbnails();

    int pct = (int)((current_group_render_index * 100) / pending_groups.size());

    progress_bar->setRange(0, 100);
    progress_bar->setValue(pct);
    progress_bar->setFormat(QString("🖼️ Generating row %1 of %2 (%3%%)...").arg(current_group_render_index).arg(pending_groups.size()).arg(pct));
    statusBar()->showMessage(QString("🖼️ Generating row %1 of %2 (%3%%)...").arg(current_group_render_index).arg(pending_groups.size()).arg(pct));

    QCoreApplication::processEvents();

    if (current_group_render_index < pending_groups.size()) {
        QTimer::singleShot(2, this, &MainWindowC::render_next_group_batch);
    } else {
        progress_bar->setRange(0, 100);
        progress_bar->setValue(100);
        progress_bar->setFormat(QString("✅ Complete! Showing %1 duplicate groups (%2 files scanned)").arg(pending_groups.size()).arg(scan_thread->result.total_scanned_files));
        statusBar()->showMessage(QString("✅ Complete! Showing %1 duplicate groups.").arg(pending_groups.size()));
    }
}

void MainWindowC::update_visible_thumbnails() {
    if (!scroll_area || row_widgets.empty()) return;

    QWidget *content = scroll_area->widget();
    if (!content) return;

    int visible_top = scroll_area->verticalScrollBar()->value() - 400;
    int visible_bottom = visible_top + scroll_area->viewport()->height() + 800;

    for (auto *row : row_widgets) {
        int row_top = row->y();
        int row_bottom = row_top + row->height();

        if (row_bottom >= visible_top && row_top <= visible_bottom) {
            for (auto *card : row->card_widgets) {
                card->load_thumbnail_lazy();
            }
        }
    }
}

void MainWindowC::select_same_filename() {
    int count = 0;
    for (auto *row : row_widgets) {
        count += row->select_same_filename_duplicates();
    }
    QMessageBox::information(this, "Selection", QString("Automatically selected **%1 duplicates** sharing exact same filename!").arg(count));
}

void MainWindowC::select_all_duplicates() {
    for (auto *row : row_widgets) {
        row->set_all_selection(true);
    }
}

void MainWindowC::deselect_all() {
    for (auto *row : row_widgets) {
        row->set_all_selection(false);
    }
}

void MainWindowC::batch_link_selected() {
    int count = 0;
    for (auto *row : row_widgets) {
        std::string master_path = row->group.master_file().filepath;
        for (auto *card : row->card_widgets) {
            if (card->is_card_selected()) {
                std::string msg;
                if (janus_create_hard_link(master_path, card->file_info.filepath, msg)) {
                    count++;
                }
            }
        }
    }
    QMessageBox::information(this, "Complete", QString("Created **%1 links** successfully!").arg(count));
}

void MainWindowC::batch_delete_selected() {
    int count = 0;
    for (auto *row : row_widgets) {
        for (auto *card : row->card_widgets) {
            if (card->is_card_selected()) {
                std::string msg;
                if (janus_delete_file(card->file_info.filepath, true, msg)) {
                    count++;
                    card->setEnabled(false);
                }
            }
        }
    }
    QMessageBox::information(this, "Complete", QString("Deleted **%1 duplicates** successfully!").arg(count));
}
