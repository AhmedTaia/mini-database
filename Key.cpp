// Haneen
#include "Key.h"
#include <iomanip>
#include <limits>
#include <sstream>

using namespace std;

string toLowerCase(string s)
{
    for (int i = 0; i < (int)s.size(); i++)
    {
        if (s[i] >= 'A' && s[i] <= 'Z')
            s[i] = s[i] - 'A' + 'a';
    }
    return s;
}

Key::Key()
{
    numeric = false;
    number = 0;
    text = "";
    lower = "";
}

Key::Key(double n)
{
    numeric = true;
    number = n;
    text = "";
    lower = "";
}

Key::Key(string t)
{
    numeric = false;
    number = 0;
    text = t;
    lower = toLowerCase(t);
}

bool Key::isNumeric() const
{
    return numeric;
}

double Key::getNumber() const
{
    return number;
}

string Key::toString() const
{
    if (!numeric)
        return text;
    ostringstream out;
    out << setprecision(numeric_limits<double>::digits10) << number;
    return out.str();
}

string Key::hashText() const
{
    if (numeric)
        return number == 0 ? "0" : toString();   // +0 and -0 compare equal
    return lower;
}

// a field is always one type so normally we compare number with number
// or text with text. if they ever mix we just put numbers first
bool Key::operator<(const Key& other) const
{
    if (numeric && other.numeric)
        return number < other.number;
    if (!numeric && !other.numeric)
        return lower < other.lower;
    return numeric;
}

bool Key::operator==(const Key& other) const
{
    if (numeric != other.numeric)
        return false;
    if (numeric)
        return number == other.number;
    return lower == other.lower;
}

bool Key::operator!=(const Key& other) const
{
    return !(*this == other);
}

bool Key::operator>(const Key& other) const
{
    return other < *this;
}

bool Key::operator<=(const Key& other) const
{
    return !(other < *this);
}

bool Key::operator>=(const Key& other) const
{
    return !(*this < other);
}
