#include "app/view_strings.h"

#include <array>

namespace lancue::settings_ui {

namespace {

struct Entry {
    const char16_t* en;
    const char16_t* fa;
};

// Same order as Str.
const std::array<Entry, static_cast<std::size_t>(Str::Count_)> kTable{{
    {u"LanCue settings", u"تنظیمات LanCue"},
    {u"Overview", u"نمای کلی"},
    {u"General", u"عمومی"},
    {u"Notifications", u"اعلان‌ها"},
    {u"Cursor", u"نشانگر"},
    {u"Layouts", u"چیدمان‌ها"},
    {u"Shortcuts", u"میان‌برها"},
    {u"About", u"درباره"},
    {u"Language", u"زبان"},
    {u"Theme", u"پوسته"},
    {u"Auto", u"خودکار"},
    {u"Light", u"روشن"},
    {u"Dark", u"تیره"},
    {u"LanCue isn't running.", u"LanCue در حال اجرا نیست."},
    {u"Couldn't save your settings. They stay active until LanCue closes.", u"تنظیمات ذخیره نشد. تا بسته‌شدن LanCue فعال می‌مانند."},
    {u"Start", u"اجرا"},
    {u"Try again", u"تلاش دوباره"},
    {u"Version", u"نسخه"},
    {u"Back", u"بازگشت"},
    {u"Forward", u"جلو"},
    {u"Search settings", u"جستجو در تنظیمات"},
    {u"Close search", u"بستن جستجو"},
    {u"Search settings", u"جستجو در تنظیمات"},
    {u"No settings found for “%1”. Try a different word.", u"چیزی برای «%1» پیدا نشد. کلمهٔ دیگری امتحان کنید."},
    {u"%1 results", u"%1 نتیجه"},
    {u"Reset to defaults", u"بازنشانی به پیش‌فرض"},
    {u"Restores appearance, notification and cursor settings. Shortcuts and layout colors stay.", u"ظاهر، اعلان و نشانگر را برمی‌گرداند. میان‌برها و رنگ چیدمان‌ها می‌مانند."},
    {u"Defaults restored", u"پیش‌فرض‌ها بازگردانده شد"},
    {u"Undo", u"بازگردانی"},
    {u"Show preview", u"نمایش پیش‌نمایش"},
    {u"Preview", u"پیش‌نمایش"},
    {u"Defaults", u"پیش‌فرض‌ها"},
    {u"Logs", u"گزارش‌ها"},
    {u"Shows it once so you can see your changes.", u"یک‌بار نمایش می‌دهد تا تغییرها را ببینید."},
    {u"Duration", u"مدت نمایش"},
    {u"How long it stays on screen.", u"مدت ماندن روی صفحه."},
    {u"Until closed", u"تا بسته‌شدن"},
    {u"Press ∞ to keep it until closed.", u"با ∞ تا بسته‌شدن می‌ماند."},
    {u"Opacity", u"کدری"},
    {u"Lower values let the screen show through.", u"مقدار کمتر یعنی شفاف‌تر."},
    {u"Position", u"موقعیت"},
    {u"Where the card appears on the screen.", u"جای نمایش کارت روی صفحه."},
    {u"top left", u"بالا چپ"},
    {u"top center", u"بالا وسط"},
    {u"top right", u"بالا راست"},
    {u"middle left", u"وسط چپ"},
    {u"center", u"مرکز"},
    {u"middle right", u"وسط راست"},
    {u"bottom left", u"پایین چپ"},
    {u"bottom center", u"پایین وسط"},
    {u"bottom right", u"پایین راست"},
    {u"Show notifications", u"نمایش اعلان‌ها"},
    {u"A small card appears when your keyboard layout changes.", u"با تغییر چیدمان کیبورد، کارت کوچکی نمایش داده می‌شود."},
    {u"Show on", u"نمایش روی"},
    {u"Which screens get the card.", u"کارت روی کدام صفحه‌ها بیاید."},
    {u"Cursor screen", u"صفحهٔ نشانگر"},
    {u"Main screen", u"صفحهٔ اصلی"},
    {u"All screens", u"همهٔ صفحه‌ها"},
    {u"Choose display…", u"انتخاب نمایشگر…"},
    {u"Display", u"نمایشگر"},
    {u"Only one display detected.", u"فقط یک نمایشگر شناسایی شد."},
    {u"Show the cursor follower", u"نمایش نشانگر همراه"},
    {u"A small label next to the cursor shows the active layout.", u"برچسب کوچکی کنار نشانگر، چیدمان فعال را نشان می‌دهد."},
    {u"Pick a color for each layout. It marks the notification and the cursor label.", u"برای هر چیدمان رنگی انتخاب کنید. روی اعلان و برچسب نشانگر دیده می‌شود."},
    {u"Only one keyboard layout is installed. Add another in your system's keyboard settings to give it a color.", u"فقط یک چیدمان کیبورد نصب شده است. برای رنگ‌دادن به چیدمان دیگر، آن را در تنظیمات کیبورد سیستم اضافه کنید."},
    {u"LanCue can't list the keyboard layouts on this system yet.", u"LanCue هنوز نمی‌تواند چیدمان‌های کیبورد این سیستم را فهرست کند."},
    {u"Looking for keyboard layouts…", u"در حال یافتن چیدمان‌های کیبورد…"},
    {u"Color", u"رنگ"},
    {u"No color", u"بدون رنگ"},
    {u"Blue", u"آبی"},
    {u"Green", u"سبز"},
    {u"Orange", u"نارنجی"},
    {u"Purple", u"بنفش"},
    {u"Red", u"قرمز"},
    {u"Teal", u"فیروزه‌ای"},
    {u"Pink", u"صورتی"},
    {u"Brown", u"قهوه‌ای"},
    {u"Other languages", u"زبان‌های دیگر"},
    {u"Convert (automatic)", u"تبدیل (خودکار)"},
    {u"Convert to English", u"تبدیل به انگلیسی"},
    {u"Convert to Persian", u"تبدیل به فارسی"},
    {u"Convert to Arabic", u"تبدیل به عربی"},
    {u"Convert to Russian", u"تبدیل به روسی"},
    {u"Convert to Turkish", u"تبدیل به ترکی"},
    {u"Convert to Hebrew", u"تبدیل به عبری"},
    {u"Show the notification", u"نمایش اعلان"},
    {u"Close the notification", u"بستن اعلان"},
    {u"Converts the selected text between the layouts it detects.", u"متن انتخاب‌شده را بین چیدمان‌های شناسایی‌شده تبدیل می‌کند."},
    {u"Shows the layout card on demand.", u"کارت چیدمان را در هر لحظه نمایش می‌دهد."},
    {u"Closes a card that stays until closed.", u"کارتی را که تا بسته‌شدن می‌ماند می‌بندد."},
    {u"Not set", u"تنظیم‌نشده"},
    {u"Press the new shortcut…", u"کلید میان‌بر جدید را بزنید…"},
    {u"Hold Ctrl and Alt, then press a key. Esc cancels.", u"Ctrl و Alt را نگه دارید و یک کلید بزنید. Esc لغو می‌کند."},
    {u"Checking…", u"در حال بررسی…"},
    {u"“%1” is already used by another app. Your previous shortcut is still active. Try a different combination.", u"ترکیب %1 قبلاً توسط برنامهٔ دیگری استفاده می‌شود. میان‌بر قبلی هنوز فعال است. ترکیب دیگری را امتحان کنید."},
    {u"“%1” is already used by another LanCue shortcut. Try a different combination.", u"ترکیب %1 قبلاً برای میان‌بر دیگری در LanCue استفاده شده است. ترکیب دیگری را امتحان کنید."},
    {u"Hold Ctrl and Alt together (Shift is optional). Shortcuts like Ctrl+C and Ctrl+V belong to the system and your apps.", u"Ctrl و Alt را با هم نگه دارید (Shift اختیاری است). میان‌برهایی مثل Ctrl+C و Ctrl+V مال سیستم و برنامه‌هاست."},
    {u"The Windows key is reserved by the system. Use Ctrl and Alt (and Shift if you like) instead.", u"کلید ویندوز برای سیستم رزرو شده است. به‌جای آن از Ctrl و Alt (و در صورت نیاز Shift) استفاده کنید."},
    {u"That key can't be used. Try a letter, a digit, Space or a function key.", u"این کلید قابل استفاده نیست. حرف، رقم، Space یا کلید F را امتحان کنید."},
    {u"The system uses this combination. Pick another one.", u"سیستم این ترکیب را استفاده می‌کند. ترکیب دیگری انتخاب کنید."},
    {u"LanCue isn't running, so shortcuts can't be changed.", u"LanCue در حال اجرا نیست؛ میان‌برها قابل تغییر نیستند."},
    {u"Keyboard layout indicator and text converter.", u"نشانگر چیدمان کیبورد و مبدل متن."},
    {u"Development build", u"نسخهٔ توسعه"},
    {u"Open log folder", u"باز کردن پوشهٔ گزارش‌ها"},
    {u"Where LanCue writes its diagnostic logs.", u"جایی که LanCue گزارش‌های عیب‌یابی را می‌نویسد."},
    {u"Developer options", u"گزینه‌های توسعه‌دهنده"},
    {u"Shows tools for troubleshooting. LanCue writes its log either way.", u"ابزارهای عیب‌یابی را نشان می‌دهد. LanCue در هر حال گزارش می‌نویسد."},
    {u"On", u"روشن"},
    {u"Off", u"خاموش"},
    {u"Running", u"در حال اجرا"},
    {u"Connecting…", u"در حال اتصال…"},
    {u"%1 layouts", u"%1 چیدمان"},
    {u"%1 of %2 configured", u"%1 از %2 تنظیم شده"},
    {u"Layout list unavailable", u"فهرست چیدمان‌ها در دسترس نیست"},
    {u"Open %1", u"باز کردن %1"},
    {u"Settings are unavailable while LanCue isn't running.", u"تا زمانی که LanCue اجرا نشده، تنظیمات در دسترس نیست."},
    {u"Minimize", u"کوچک‌کردن"},
    {u"Close", u"بستن"},
    {u"Show or hide menu names", u"نمایش یا پنهان‌کردن نام منوها"},
    {u"Command line", u"خط فرمان"},
    {u"Start LanCue when I sign in", u"اجرای LanCue با شروع سیستم"},
    {u"LanCue starts quietly in the tray.", u"LanCue بی‌صدا شروع می‌شود و آیکون آن کنار ساعت می‌ماند."},
    {u"Couldn't change the startup setting.", u"تنظیم اجرا با شروع سیستم تغییر نکرد."},
    {u"lancue-core wasn't found next to the settings app, so it can't be set to start with the system.", u"lancue-core کنار برنامهٔ تنظیمات پیدا نشد، پس نمی‌توان آن را برای اجرا با سیستم ثبت کرد."},
    {u"When I close the window", u"وقتی پنجره را می‌بندم"},
    {u"In the tray LanCue keeps working. Quit also stops the background service.", u"با بستن پنجره، LanCue در پس‌زمینه کار می‌کند و آیکون آن کنار ساعت می‌ماند. با «خروج کامل»، سرویس پس‌زمینه هم متوقف می‌شود."},
    {u"Keep running in the tray", u"ادامه در پس‌زمینه"},
    {u"Quit LanCue", u"خروج کامل"},
    {u"Check automatically", u"بررسی خودکار"},
    {u"How often LanCue looks for a new version on its own.", u"هر چند وقت LanCue خودش نسخهٔ جدید را بررسی کند."},
    {u"Never", u"هرگز"},
    {u"Daily", u"روزانه"},
    {u"Weekly", u"هفتگی"},
    {u"Monthly", u"ماهانه"},
    {u"Download and install automatically", u"دانلود و نصب خودکار"},
    {u"New versions are installed in the background without asking.", u"نسخه‌های جدید بدون پرسش در پس‌زمینه نصب می‌شوند."},
    {u"Your update choices are saved now. The update service that uses them arrives in a later version.", u"انتخاب‌های شما همین حالا ذخیره می‌شود. سرویسی که از آن‌ها استفاده می‌کند در نسخهٔ بعدی می‌آید."},
    {u"Check for updates", u"بررسی به‌روزرسانی"},
    {u"Not available yet. It arrives with the update service.", u"هنوز در دسترس نیست. همراه سرویس به‌روزرسانی می‌آید."},
    {u"Check now", u"بررسی کن"},
    {u"Source code and releases", u"کد منبع و نسخه‌ها"},
    {u"The LanCue repository on GitHub.", u"مخزن LanCue در GitHub."},
    {u"Open on GitHub", u"باز کردن در GitHub"},
    {u"The repository address isn't set in this build.", u"آدرس مخزن در این ساخت تنظیم نشده است."},
    {u"Background service (lancue-core)", u"سرویس پس‌زمینه (lancue-core)"},
    {u"Watches the keyboard layout, shows notifications and handles shortcuts. Turning it off stops all of that until you turn it on again.", u"چیدمان کیبورد را زیر نظر دارد، اعلان نشان می‌دهد و میان‌برها را اجرا می‌کند. با خاموش‌کردن آن، همهٔ این‌ها تا روشن‌کردن دوباره متوقف می‌شود."},
    {u"Couldn't start lancue-core. Is it in the same folder as the settings app?", u"lancue-core اجرا نشد. آیا کنار برنامهٔ تنظیمات است؟"},
    {u"To convert text, select it first. Then press the shortcut.", u"برای تبدیل متن، اول آن را انتخاب کنید و بعد میان‌بر را بزنید."},
    {u"%1 shortcuts", u"%1 میان‌بر"},
    {u"LanCue can also be used from the command line, without the settings window or the background service. It converts text between keyboard layouts, which suits scripts and pipes.", u"LanCue را می‌توان از خط فرمان هم استفاده کرد، بدون پنجرهٔ تنظیمات و سرویس پس‌زمینه. متن را بین چیدمان‌های کیبورد تبدیل می‌کند و برای اسکریپت‌ها و ترکیب با دستورهای دیگر مناسب است."},
    {u"Examples", u"نمونه‌ها"},
    {u"Convert text typed in the wrong layout to Persian", u"تبدیل متنی که با چیدمان اشتباه تایپ شده به فارسی"},
    {u"Say which layout it was typed in", u"مشخص‌کردن چیدمانی که متن با آن تایپ شده"},
    {u"Read the text from another command", u"خواندن متن از خروجی یک دستور دیگر"},
    {u"Only show which layout it detects", u"فقط نمایش چیدمانی که تشخیص می‌دهد"},
    {u"Layout names: en-us, fa-ir, ar-sa, ru-ru, tr-tr, he-il.", u"نام چیدمان‌ها: en-us، fa-ir، ar-sa، ru-ru، tr-tr، he-il."},
    {u"Where the command is", u"محل دستور"},
    {u"Add this folder to your PATH to run lancue-cli from any folder.", u"برای اجرای lancue-cli از هر پوشه، این پوشه را به PATH اضافه کنید."},
    {u"Open folder", u"باز کردن پوشه"},
    {u"Copy", u"کپی"},
    {u"Copied", u"کپی شد"},
    {u"Starts with the system", u"با سیستم شروع می‌شود"},
    {u"Starts manually", u"دستی شروع می‌شود"},
    {u"Stopped", u"متوقف"},
    {u"Not set", u"تنظیم‌نشده"},
    {u"s", u"ثانیه"},
    {u"LanCue", u"LanCue"},
}};

} // namespace

QString text(Str id, i18n::AppLanguage language) {
    const Entry& entry = kTable[static_cast<std::size_t>(id)];
    if (language == i18n::AppLanguage::Persian) {
        // A leading right-to-left mark makes the whole paragraph run right to
        // left even when it starts with a Latin word ("LanCue ..."); without it
        // Qt takes the direction of the first letter and scrambles the line.
        return QChar(0x200F) + QString::fromUtf16(entry.fa);
    }
    return QString::fromUtf16(entry.en);
}

QString formatSeconds(int milliseconds, i18n::AppLanguage language) {
    QString number = QString::number(milliseconds / 1000.0, 'f', 1);
    if (language == i18n::AppLanguage::Persian) {
        number = localizeDigits(number, language);
        number.replace(QLatin1Char('.'), QChar(0x066B)); // Arabic decimal separator
        QString unit = text(Str::UnitSeconds, language);
        unit.remove(QChar(0x200F));
        return number + QLatin1Char(' ') + unit;
    }
    return ltrValue(number + QStringLiteral(" s"));
}

QString formatPercent(int percent, i18n::AppLanguage language) {
    if (language == i18n::AppLanguage::Persian) {
        return localizeDigits(QString::number(percent), language) + QChar(0x066A); // Arabic percent sign
    }
    return ltrValue(QString::number(percent) + QLatin1Char('%'));
}

QString ltrValue(const QString& s) {
    return QChar(0x200E) + s + QChar(0x200E); // LRM before and after
}

QString localizeDigits(const QString& s, i18n::AppLanguage language) {
    if (language != i18n::AppLanguage::Persian) {
        return s;
    }
    QString out = s;
    for (QChar& ch : out) {
        if (ch >= QLatin1Char('0') && ch <= QLatin1Char('9')) {
            ch = QChar(static_cast<char16_t>(0x06F0 + (ch.unicode() - u'0')));
        }
    }
    return out;
}

} // namespace lancue::settings_ui
