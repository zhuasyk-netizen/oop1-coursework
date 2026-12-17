#pragma once
#include <QPainter>
#include <QPointF>
#include <QRectF>
#include <QSizeF>
#include <QString>
#include <functional>
#include <vector>

// Один пункт меню: кнопка (с необязательным значением справа, как в настройках),
// поле для ввода текста или ползунок (громкость).
struct MenuItem {
    enum class Kind { Button, TextField, Slider };

    Kind kind = Kind::Button;
    QString label;
    QString hint;                          // подсказка внизу экрана, когда пункт выбран
    std::function<void()> onActivate;      // что делает кнопка
    std::function<QString()> value;        // текст справа ("ВКЛ"/"ВЫКЛ", название клавиши)
    QString* text = nullptr;               // для поля ввода: куда писать
    int maxLength = 14;
    int* intValue = nullptr;               // для ползунка: что менять
    int minValue = 0;
    int maxValue = 100;
    int step = 5;                          // шаг при управлении стрелками
    std::function<void()> onChange;        // вызывается при изменении ползунка
    QRectF rect;
};

// Простое меню: рисуется само, понимает мышь и клавиатуру.
class Menu {
public:
    void clear();
    void setItemWidth(double width) { m_itemWidth = width; }
    void setCompact(bool compact) { m_itemHeight = compact ? 44.0 : 52.0; m_gap = compact ? 10.0 : 14.0; }
    void addButton(const QString& label, std::function<void()> onActivate,
                   std::function<QString()> value = nullptr, const QString& hint = QString());
    void addTextField(const QString& label, QString* target, int maxLength = 14);
    void addSlider(const QString& label, int* target, std::function<void()> onChange,
                   const QString& hint = QString());

    double height() const;                          // общая высота всех пунктов
    void layout(const QSizeF& area, double top);    // расставить пункты по центру
    void draw(QPainter& p, double time) const;

    bool mouseMove(const QPointF& pos, bool leftDown);   // true, если выбран другой пункт
    bool mousePress(const QPointF& pos);                 // true, если нажали на пункт
    void mouseRelease() { m_dragging = -1; }
    void moveSelection(int delta);
    void activateSelected();
    bool adjust(int direction);                     // стрелки влево/вправо на ползунке
    void setSelected(int index) { m_selected = index; }

    bool selectedIsTextField() const;
    bool typeText(const QString& text);             // ввод символов в поле
    bool backspace();
    QString selectedHint() const;

private:
    QRectF sliderBar(const MenuItem& item) const;
    void setSliderFromX(MenuItem& item, double x);

    std::vector<MenuItem> m_items;
    int m_selected = 0;
    int m_dragging = -1;          // какой ползунок сейчас тянут мышью
    double m_itemWidth = 400.0;
    double m_itemHeight = 52.0;   // высота пункта (меньше в компактном режиме)
    double m_gap = 14.0;          // промежуток между пунктами
};
