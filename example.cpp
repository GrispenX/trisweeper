#include <array>
#include <optional>
#include <exception>
#include <cstdint>

enum class CellType 
{
    TYPE_MINE,
    TYPE_NOT_MINE
};

struct FieldLocation
{
    std::int32_t row;
    std::int32_t column;

    FieldLocation operator+(const FieldLocation &other) const
    {
        return FieldLocation{
            .row = row + other.row,
            .column = column + other.column
        };
    }
};

// FieldLocation getLocationFromScreenCoordinates(int x, int y);

class Minefield
{
public:
    std::optional<CellType> getCellType(const FieldLocation &location)
    {
        return m_field[location.row][location.column];
    }

    std::size_t countMinesAround(const FieldLocation &pos)
    {
        /*
         0    /\1 /\ 3/\ 5/\
             /_0\/_2\/_4\/_6\
         1   \ 0/\ 2/\ 4/\ 6/
              \/_1\/_3\/_5\/
         2    /\1 /\ 3/\ 5/\
             /_0\/_2\/_4\/_6\
         3   \ 0/\ 2/\ 4/\ 6/
              \/_1\/_3\/_5\/
        */

        const std::array<FieldLocation, 12> positionOffsets{
            FieldLocation{0, -1},
            FieldLocation{0, -2},
            FieldLocation{-1, -2},
            FieldLocation{-1, -2},
            FieldLocation{-1, 0},
            FieldLocation{-1, 0},
            FieldLocation{-1, 2},
            FieldLocation{-1, 2}
        };

        std::size_t minesCount = 0;
        for (const FieldLocation &offset: positionOffsets)
        {
            const FieldLocation resultPosition = pos + offset;
            if (resultPosition.row < 0 || resultPosition.row >= FIELD_HEIGHT ||
                resultPosition.column < 0 || resultPosition.column >= FIELD_WIDTH)
            {
                continue;
            }
            else
            {
                minesCount += (getCellType(resultPosition) == CellType::TYPE_MINE) ? 1 : 0;
            }
        }

        return minesCount;
    }

private:
    static constexpr std::size_t FIELD_WIDTH = 10;
    static constexpr std::size_t FIELD_HEIGHT = 10;
    std::array<std::array<CellType, FIELD_HEIGHT>, FIELD_WIDTH> m_field;
};


int main()
{
}


/*
  /\    /\    /\    /\    /\
 /  \  /  \  /  \  /  \  /  \
/____\/____\/____\/____\/____\
\    /\    /\    /\    /\    /
 \  /  \  /  \  /  \  /  \  /
  \/    \/    \/    \/    \/
*/