#include "Menu.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr double kCaptionHeight = 26.0;   // подпись над полем ввода
}

void Menu::clear() {
    m_items.clear();
    m_selected = 0;
    m_dragging = -1;
}

void Menu::addButton(const QString& label, std::function<void()> onActivate,
                     std::function<QString()> value, const QString& hint) {
    MenuItem item;
    item.kind = MenuItem::Kind::Button;
    item.label = label;
    item.onActivate = std::move(onActivate);
    item.value = std::move(value);
    item.hint = hint;
    m_items.push_back(std::move(item));
}

void Menu::addTextField(const QString& label, QString* target, int maxLength) {
    MenuItem item;
    item.kind = MenuItem::Kind::TextField;
    item.label = label;
    item.text = target;
    item.maxLength = maxLength;
    m_items.push_back(std::move(item));
}

void Menu::addSlider(const QString& label, int* target, std::function<void()> onChange,
                     const QString& hint) {
    MenuItem item;
    item.kind = MenuItem::Kind::Slider;
    item.label = label;
    item.intValue = target;
    item.onChange = std::move(onChange);
    item.hint = hint;
    m_items.push_back(std::move(item));
}

double Menu::height() const {
    double h = 0.0;
    for (const MenuItem& item : m_items) {
        if (item.kind == MenuItem::Kind::TextField)
            h += kCaptionHeight;
        h += m_itemHeight + m_gap;
    }
    return h > 0.0 ? h - m_gap : 0.0;
}

void Menu::layout(const QSizeF& area, double top) {
    const double x = (area.width() - m_itemWidth) / 2.0;
    double y = top;
    for (MenuItem& item : m_items) {
        if (item.kind == MenuItem::Kind::TextField)
            y += kCaptionHeight;
        item.rect = QRectF(x, y, m_itemWidth, m_itemHeight);
        y += m_itemHeight + m_gap;
    }
}

QRectF Menu::sliderBar(const MenuItem& item) const {
    const double left = item.rect.left() + m_itemWidth * 0.46;
    const double right = item.rect.right() - 74.0;
    return QRectF(left, item.rect.center().y() - 4.0, right - left, 8.0);
}

void Menu::setSliderFromX(MenuItem& item, double x) {
    if (!item.intValue)
        return;
    const QRectF bar = sliderBar(item);
    const double ratio = std::clamp((x - bar.left()) / bar.width(), 0.0, 1.0);
    const int value = item.minValue + static_cast<int>(std::lround(ratio * (item.maxValue - item.minValue)));
    if (value != *item.intValue) {
        *item.intValue = value;
        if (item.onChange)
            item.onChange();
    }
}

void Menu::draw(QPainter& p, double time) const {
    QFont big = p.font();
    big.setPointSize(15);
    big.setBold(true);
    QFont small = p.font();
    small.setPointSize(10);
    small.setBold(true);

    for (size_t i = 0; i < m_items.size(); ++i) {
        const MenuItem& item = m_items[i];
        const bool selected = static_cast<int>(i) == m_selected;

        if (item.kind == MenuItem::Kind::TextField) {
            p.setFont(small);
            p.setPen(QColor(255, 255, 255, 170));
            p.drawText(QRectF(item.rect.left(), item.rect.top() - kCaptionHeight,
                              item.rect.width(), kCaptionHeight),
                       Qt::AlignLeft | Qt::AlignVCenter, item.label);
        }

        if (selected) {                                   // свечение вокруг выбранного
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(255, 210, 110, 50));
            p.drawRoundedRect(item.rect.adjusted(-5, -5, 5, 5), 16, 16);
        }
        p.setPen(QPen(selected ? QColor(255, 225, 140) : QColor(255, 255, 255, 70),
                      selected ? 2.5 : 1.5));
        p.setBrush(selected ? QColor(255, 255, 255, 45) : QColor(0, 0, 0, 150));
        p.drawRoundedRect(item.rect, 12, 12);

        p.setFont(big);
        const QRectF inner = item.rect.adjusted(18, 0, -18, 0);

        if (item.kind == MenuItem::Kind::TextField) {
            const QString shown = item.text ? *item.text : QString();
            if (shown.isEmpty() && !selected) {
                p.setPen(QColor(255, 255, 255, 110));
                p.drawText(inner, Qt::AlignVCenter | Qt::AlignLeft, "введите имя");
            } else {
                const bool caret = selected && std::fmod(time, 1.0) < 0.5;   // мигающий курсор
                p.setPen(Qt::white);
                p.drawText(inner, Qt::AlignVCenter | Qt::AlignLeft,
                           shown + QString(caret ? "|" : ""));
            }
        } else if (item.kind == MenuItem::Kind::Slider) {
            p.setPen(Qt::white);
            p.drawText(inner, Qt::AlignVCenter | Qt::AlignLeft, item.label);

            const int value = item.intValue ? *item.intValue : 0;
            const double ratio = (item.maxValue > item.minValue)
                ? static_cast<double>(value - item.minValue) / (item.maxValue - item.minValue) : 0.0;
            const QRectF bar = sliderBar(item);

            p.setPen(Qt::NoPen);
            p.setBrush(QColor(255, 255, 255, 60));                  // дорожка
            p.drawRoundedRect(bar, 4, 4);
            p.setBrush(selected ? QColor(255, 210, 110) : QColor(110, 200, 255));
            p.drawRoundedRect(QRectF(bar.left(), bar.top(), bar.width() * ratio, bar.height()), 4, 4);
            p.setBrush(Qt::white);                                  // ползунок
            p.drawEllipse(QPointF(bar.left() + bar.width() * ratio, bar.center().y()), 9.0, 9.0);

            p.setPen(QColor(255, 225, 140));
            p.drawText(inner, Qt::AlignVCenter | Qt::AlignRight, QString("%1%").arg(value));
        } else if (item.value) {
            p.setPen(Qt::white);
            p.drawText(inner, Qt::AlignVCenter | Qt::AlignLeft, item.label);
            const QString v = item.value();
            p.setPen(v == "ВКЛ" ? QColor(110, 230, 130)
                                : (v == "ВЫКЛ" ? QColor(255, 120, 110) : QColor(255, 225, 140)));
            p.drawText(inner, Qt::AlignVCenter | Qt::AlignRight, v);
        } else {
            p.setPen(Qt::white);
            p.drawText(item.rect, Qt::AlignCenter, item.label);
        }
    }
}

bool Menu::mouseMove(const QPointF& pos, bool leftDown) {
    if (m_dragging >= 0) {                                 // тянем ползунок
        if (leftDown) {
            setSliderFromX(m_items[m_dragging], pos.x());
            return false;
        }
        m_dragging = -1;
    }
    bool changed = false;
    for (size_t i = 0; i < m_items.size(); ++i) {
        if (m_items[i].rect.contains(pos) && m_selected != static_cast<int>(i)) {
            m_selected = static_cast<int>(i);
            changed = true;
        }
    }
    return changed;
}

bool Menu::mousePress(const QPointF& pos) {
    for (size_t i = 0; i < m_items.size(); ++i) {
        if (!m_items[i].rect.contains(pos))
            continue;
        m_selected = static_cast<int>(i);
        if (m_items[i].kind == MenuItem::Kind::TextField)
            return true;                                   // просто выбрали поле для ввода
        if (m_items[i].kind == MenuItem::Kind::Slider) {
            m_dragging = static_cast<int>(i);
            setSliderFromX(m_items[i], pos.x());
            return true;
        }
        const std::function<void()> action = m_items[i].onActivate;   // копия: действие может менять экран
        if (action)
            action();
        return true;
    }
    return false;
}

void Menu::moveSelection(int delta) {
    const int n = static_cast<int>(m_items.size());
    if (n == 0)
        return;
    m_selected = ((m_selected + delta) % n + n) % n;
}

void Menu::activateSelected() {
    if (m_items.empty())
        return;
    const MenuItem& item = m_items[m_selected];
    if (item.kind == MenuItem::Kind::TextField) {          // Enter в поле - переходим к следующему пункту
        moveSelection(1);
        return;
    }
    if (item.kind == MenuItem::Kind::Slider)
        return;
    const std::function<void()> action = item.onActivate;
    if (action)
        action();
}

bool Menu::adjust(int direction) {
    if (m_items.empty())
        return false;
    MenuItem& item = m_items[m_selected];
    if (item.kind != MenuItem::Kind::Slider || !item.intValue)
        return false;
    const int value = std::clamp(*item.intValue + direction * item.step, item.minValue, item.maxValue);
    if (value != *item.intValue) {
        *item.intValue = value;
        if (item.onChange)
            item.onChange();
    }
    return true;
}

bool Menu::selectedIsTextField() const {
    return !m_items.empty() && m_items[m_selected].kind == MenuItem::Kind::TextField;
}

bool Menu::typeText(const QString& text) {
    if (!selectedIsTextField())
        return false;
    const MenuItem& item = m_items[m_selected];
    if (!item.text)
        return false;
    bool changed = false;
    for (const QChar ch : text) {
        if (ch.isPrint() && item.text->size() < item.maxLength) {
            item.text->append(ch);
            changed = true;
        }
    }
    return changed;
}

bool Menu::backspace() {
    if (!selectedIsTextField())
        return false;
    const MenuItem& item = m_items[m_selected];
    if (!item.text || item.text->isEmpty())
        return false;
    item.text->chop(1);
    return true;
}

QString Menu::selectedHint() const {
    return m_items.empty() ? QString() : m_items[m_selected].hint;
}
