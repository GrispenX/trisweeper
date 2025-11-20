#include <iostream>
#include <iomanip>
#include <vector>
#include <array>
#include <random>
#include <raylib.h>

enum class CellVariant
{
    MINE,
    NUMBER
};

enum class CellState
{
    OPENED,
    CLOSED,
    FLAGGED
};

enum class SweepResult
{
    BLOWN,
    SAFE
};

class Cell
{
private:
    CellVariant m_Variant;
    CellState m_State;

public:
    Cell(CellVariant variant)
    {
        m_Variant = variant;
        m_State = CellState::CLOSED;
    }

    SweepResult Sweep()
    {
        if(m_State == CellState::CLOSED)
        {
            m_State = CellState::OPENED;
            if(m_Variant == CellVariant::MINE)
            {
                return SweepResult::BLOWN;
            }
        }
        return SweepResult::SAFE;
    }

    void Flag()
    {
        if(m_State == CellState::CLOSED)
        {
            m_State = CellState::FLAGGED;
        }
        else if(m_State == CellState::FLAGGED)
        {
            m_State = CellState::CLOSED;
        }
    }

    CellVariant GetVariant()
    {
        return m_Variant;
    }

    CellState GetState()
    {
        return m_State;
    }
};

struct FieldLocation
{
    std::int32_t row;
    std::int32_t col;

    FieldLocation operator+(const FieldLocation &other) const
    {
        return FieldLocation{
            .row = row + other.row,
            .col = col + other.col
        };
    }
};

class MineField
{
private:
    std::size_t m_Width;
    std::size_t m_Height;
    std::vector<std::vector<Cell>> m_Field;

    std::array<FieldLocation, 12> GetOffsets(FieldLocation pos)
    {
        const std::array<FieldLocation, 12> normal_offsets {
            FieldLocation{-1, 0},
            FieldLocation{-1, 1},
            FieldLocation{0, 1},
            FieldLocation{0, 2},
            FieldLocation{1, 2},
            FieldLocation{1, 1},
            FieldLocation{1, 0},
            FieldLocation{1, -1},
            FieldLocation{1, -2},
            FieldLocation{0, -2},
            FieldLocation{0, -1},
            FieldLocation{-1, -1}
        };
        const std::array<FieldLocation, 12> flipped_offsets {
            FieldLocation{-1, 0},
            FieldLocation{-1, 1},
            FieldLocation{-1, 2},
            FieldLocation{0, 2},
            FieldLocation{0, 1},
            FieldLocation{1, 1},
            FieldLocation{1, 0},
            FieldLocation{1, -1},
            FieldLocation{0, -1},
            FieldLocation{0, -2},
            FieldLocation{-1, -2},
            FieldLocation{-1, -1}
        };
        if((pos.row + pos.col) % 2 == 0)
        {
            return flipped_offsets;
        }
        else
        {
            return normal_offsets;
        }
    }
    
    void SweepAroundZero(FieldLocation pos)
    {
        if(pos.row < 0 || pos.row >= m_Height ||
           pos.col < 0 || pos.col >= m_Width)
        {
            return;
        }
    
        if(GetCell(pos).GetState() != CellState::CLOSED)
        {
            return;
        }
    
        m_Field[pos.row][pos.col].Sweep();
        if(CountMinesAround(pos) == 0)
        {
            for(const FieldLocation offset : GetOffsets(pos))
            {
                const FieldLocation result_pos = pos + offset;
                SweepAroundZero(result_pos);
            }
        }
    }

    public:
    MineField(std::size_t width, std::size_t height)
    {
        m_Width = width;
        m_Height = height;
        for(std::size_t r = 0; r < height; r++)
        {
            std::vector<Cell> row;
            for(std::size_t c = 0; c < width; c++)
            {
                row.push_back(Cell(CellVariant::NUMBER));
            }
            m_Field.push_back(row);
        }
    }

    MineField(std::size_t width, std::size_t height, size_t mines, FieldLocation safe_zone)
    {
        m_Width = width;
        m_Height = height;
        for(std::size_t r = 0; r < height; r++)
        {
            std::vector<Cell> row;
            for(std::size_t c = 0; c < width; c++)
            {
                row.push_back(Cell(CellVariant::NUMBER));
            }
            m_Field.push_back(row);
        }
        
        std::size_t placed_mines = 0;
        while(placed_mines < mines)
        {
            size_t row = rand() % height;
            size_t col = rand() % width;

            if(m_Field[row][col].GetVariant() == CellVariant::MINE)
            {
                continue;
            }
            if(safe_zone.row == row && safe_zone.col == col)
            {
                continue;
            }
            m_Field[row][col] = Cell(CellVariant::MINE);
            placed_mines++;
        }
        Sweep(safe_zone);
    }
   
    SweepResult Sweep(FieldLocation pos)
    {
        if(pos.row < 0 || pos.row >= m_Height ||
           pos.col < 0 || pos.col >= m_Width)
        {
            return SweepResult::SAFE;
        }

        Cell cell = GetCell(pos);
        CellState cell_state = cell.GetState();
        CellVariant cell_variant = cell.GetVariant();

        if(cell_state == CellState::OPENED)
        {
            if(CountFlagsAround(pos) >= CountMinesAround(pos))
            {
                for(FieldLocation offset : GetOffsets(pos))
                {
                    const FieldLocation result_pos = pos + offset;
                    if(result_pos.row < 0 || result_pos.row >= m_Height ||
                       result_pos.col < 0 || result_pos.col >= m_Width)
                    {
                        continue;
                    }

                    if(CountMinesAround(result_pos) == 0)
                    {
                        SweepAroundZero(result_pos);
                    }
                    else
                    {
                        if(m_Field[result_pos.row][result_pos.col].Sweep() == SweepResult::BLOWN)
                        {
                            return SweepResult::BLOWN;
                        }
                    }
                }
            }
            return SweepResult::SAFE;
        }
        else if (CountMinesAround(pos) == 0 && GetCell(pos).GetVariant() != CellVariant::MINE)
        {
            SweepAroundZero(pos);
            return SweepResult::SAFE;
        }
        else
        {
            return m_Field[pos.row][pos.col].Sweep();
        }
    }

    void Flag(FieldLocation pos)
    {
        if(pos.row >= 0 && pos.row < m_Height &&
           pos.col >= 0 && pos.col < m_Width)
        {
            m_Field[pos.row][pos.col].Flag();
        }
    }

    Cell GetCell(FieldLocation pos)
    {
        return m_Field[pos.row][pos.col];
    }

    std::size_t GetWidth()
    {
        return m_Width;
    }

    std::size_t GetHeight()
    {
        return m_Height;
    }

    std::size_t CountMinesAround(FieldLocation pos)
    {
        std::size_t count_mines = 0;
        for (const FieldLocation &offset : GetOffsets(pos))
        {
            const FieldLocation result_pos = pos + offset;
            if(result_pos.row >= 0 && result_pos.row < m_Height &&
               result_pos.col >= 0 && result_pos.col < m_Width)
            {
                if(m_Field[result_pos.row][result_pos.col].GetVariant() == CellVariant::MINE)
                {
                    count_mines++;
                }
            }
        }
        return count_mines;
    }

    std::size_t CountFlagsAround(FieldLocation pos)
    {
        std::size_t count_flags = 0;
        for (const FieldLocation &offset : GetOffsets(pos))
        {
            FieldLocation result_pos = pos + offset;
            if(result_pos.row >= 0 && result_pos.row < m_Height &&
                result_pos.col >= 0 && result_pos.col < m_Width)
            {
                if(m_Field[result_pos.row][result_pos.col].GetState() == CellState::FLAGGED)
                {
                    count_flags++;
                }
            }
        }
        return count_flags;
    }
};

std::string GenerateCellText(MineField minefield, FieldLocation pos)
{
    std::string text = "";
    Cell cell = minefield.GetCell(pos);
    CellState cell_state = cell.GetState();
    CellVariant cell_variant = cell.GetVariant();
    if(cell_state == CellState::FLAGGED)
    {
        text = "F";
    }
    else if(cell_state == CellState::OPENED)
    {
        if(cell_variant == CellVariant::MINE)
        {
            text = "M";
        }
        else
        {
            const size_t mines_around = minefield.CountMinesAround(pos);
            text = mines_around > 0 ? std::to_string(mines_around) : "";
        }
    }
    return text;
}

void DrawMinefield(MineField minefield, float cell_side, Vector2 pos, Font font, float font_size, float spacing)
{
    const float x_step = cell_side / 2;
    const float y_step = cell_side / (float)sin(M_PI / 3);
    const float idk = 2 * y_step / 3;
    for(int r = 0; r < minefield.GetHeight(); r++)
    {
        for(int c = 0; c < minefield.GetWidth(); c++)
        {
            Vector2 v1, v2, v3, cell_mid, text_pos;
            Color cell_color, cell_text_color, cell_outline_color = BLACK;
            const char* text;

            if((r + c) % 2 == 0)
            {
                v1.x = pos.x + c * x_step;
                v1.y = pos.y + r * y_step;
                v2.x = pos.x + (c + 1) * x_step;
                v2.y = pos.y + (r + 1) * y_step;
                v3.x = pos.x + (c + 2) * x_step;
                v3.y = pos.y + r * y_step;
                cell_mid.x = (v1.x + v3.x) / 2;
                cell_mid.y = v2.y - idk;
            }
            else
            {
                v1.x = pos.x + (c + 1) * x_step;
                v1.y = pos.y + r * y_step;
                v2.x = pos.x + c * x_step;
                v2.y = pos.y + (r + 1) * y_step;
                v3.x = pos.x + (c + 2) * x_step;
                v3.y = pos.y + (r + 1) * y_step;
                cell_mid.x = (v2.x + v3.x) / 2;
                cell_mid.y = v1.y + idk;
            }

            Cell cell = minefield.GetCell(FieldLocation{.row = r, .col = c});
            const CellState cell_state = cell.GetState();
            const CellVariant cell_variant = cell.GetVariant();
            if(cell_state == CellState::OPENED)
            {
                if(cell_variant == CellVariant::MINE)
                {
                    cell_color = RED;
                    cell_text_color = WHITE;
                }
                else
                {
                    cell_color = DARKGRAY;
                    cell_text_color = WHITE;
                }
            }
            else
            {
                cell_color = WHITE;
                cell_text_color = RED;
            }
            
            DrawTriangle(v1, v2, v3, cell_color);
            DrawTriangleLines(v1, v2, v3, cell_outline_color);

            text = GenerateCellText(minefield, FieldLocation{r, c}).c_str();
            if(text != "")
            {
                Vector2 text_size = MeasureTextEx(font, text, font_size, spacing);
                text_pos.x = cell_mid.x - text_size.x / 2;
                text_pos.y = cell_mid.y - text_size.y / 2;
                DrawTextEx(font, text, text_pos, font_size, spacing, cell_text_color);
            }
        }
    }
}

FieldLocation ParseCoordinates(const Vector2 pos, const float cell_side)
{
    const float cell_height = cell_side / (float)sin(M_PI / 3);

    FieldLocation cell_pos;
    cell_pos.row = pos.y / cell_height;
    cell_pos.col = 2 * pos.x / cell_side;

    const Vector2 pos_rel {
        .x = pos.x - cell_side / 2 * cell_pos.col,
        .y = pos.y - cell_height * cell_pos.row
    };

    if((cell_pos.row + cell_pos.col) % 2 == 0)
    {
        if((pos_rel.y * (cell_side / 2) / cell_height) > pos_rel.x)
        {
            cell_pos.col--;
        }
    }
    else
    {
        if((pos_rel.y * (cell_side / -2) / cell_height) + (cell_side / 2) > pos_rel.x)
        {
            cell_pos.col--;
        }
    }
    return cell_pos;
}

enum class GameState
{
    MAIN_MENU,
    GAME_START,
    PLAYING,
    WIN,
    LOSE
};



int main()
{
    const char* lose_text = "You lose! noooob";
    const char* win_text = "You win!";

    const std::size_t minefield_width = 35;
    const std::size_t minefield_height = 20;
    const std::size_t mines = 100;

    srand(time(NULL));
    MineField minefield(minefield_width, minefield_height);
    
    const float cell_side = 40;
    const float y_step = cell_side / (float)sin(M_PI / 3);
    const float x_step = cell_side / 2;

    const int window_width = (minefield_width + 1) * x_step;
    const int window_height = minefield_height * y_step;
    const Vector2 minefield_pos = {.x = 0, .y = 0};

    InitWindow(window_width, window_height, "TriSweeper");
    SetTargetFPS(60);

    const int font_size = 18;
    const float font_spacing = 1;
    Font font = LoadFontEx("UbuntuMono-Bold.ttf", 18, NULL, 0);

    SetTextureFilter(font.texture, TEXTURE_FILTER_POINT);

    GameState game_state = GameState::GAME_START;

    while(!WindowShouldClose())
    {
        BeginDrawing();
        ClearBackground(DARKGRAY);

        Vector2 mouse_pos = GetMousePosition();

        switch (game_state)
        {
        case GameState::MAIN_MENU:
            break;
        
        case GameState::GAME_START:
        {
            const FieldLocation cell_on_cursor = ParseCoordinates(mouse_pos, cell_side);
            DrawMinefield(minefield, cell_side, minefield_pos, font, font_size, font_spacing);
            if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            {
                minefield = MineField(minefield_width, minefield_height, mines, cell_on_cursor);
                game_state = GameState::PLAYING;
            }
            break;
        }
        case GameState::PLAYING:
        {
            const FieldLocation cell_on_cursor = ParseCoordinates(mouse_pos, cell_side);
            DrawMinefield(minefield, cell_side, minefield_pos, font, font_size, font_spacing);
            if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            {
                if(minefield.Sweep(cell_on_cursor) == SweepResult::BLOWN)
                {
                    game_state = GameState::LOSE;
                }
            }
            else if(IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))
            {
                minefield.Flag(cell_on_cursor);
            }
            break;
        }
        case GameState::WIN:
        {
            DrawMinefield(minefield, cell_side, minefield_pos, font, font_size, font_spacing);
            const Vector2 text_size = MeasureTextEx(font, win_text, font_size, font_spacing);
            const Vector2 text_pos = {
                .x = window_width / 2 - text_size.x / 2,
                .y = window_height / 2 - text_size.y / 2
            };
            DrawTextEx(font, win_text, text_pos, font_size, font_spacing, GREEN);
            break;
        }
        case GameState::LOSE:
        {
            DrawMinefield(minefield, cell_side, minefield_pos, font, font_size, font_spacing);
            const Vector2 text_size = MeasureTextEx(font, lose_text, 40, font_spacing);
            const Vector2 text_pos = {
                .x = window_width / 2 - text_size.x / 2,
                .y = window_height / 2 - text_size.y / 2
            };
            DrawRectangle(text_pos.x - 5, text_pos.y - 5, text_size.x + 10, text_size.y + 10, ColorAlpha(DARKGRAY, 0.85));
            DrawTextEx(font, lose_text, text_pos, 40, font_spacing, RED);
            if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            {
                minefield = MineField(minefield_width, minefield_height);
                game_state = GameState::GAME_START;
            }
            break;
        }
        }

        EndDrawing();
    }

    // bool is_game_started = false;

    // while(!WindowShouldClose())
    // {
    //     Vector2 mouse_pos = GetMousePosition();
    //     mouse_pos.x -= window_margin;
    //     mouse_pos.y -= window_margin;
    //     const FieldLocation cell_on_cursor = ParseCoordinates(mouse_pos, cell_side);
    //     if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    //     {
    //         if(is_game_started)
    //         {
    //             minefield.Sweep(cell_on_cursor);
    //         }
    //         else
    //         {
    //             minefield = MineField(minefield_width, minefield_height, mines, cell_on_cursor);
    //             is_game_started = true;
    //         }
    //     }
    //     else if(IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))
    //     {
    //         minefield.Flag(cell_on_cursor);
    //     }
    //     BeginDrawing();
    //     ClearBackground(DARKGRAY);
    //     const Vector2 start_pos {.x = window_margin, .y = window_margin};
    //     DrawMinefield(minefield, cell_side, start_pos, font, 18, 1);
    //     EndDrawing();
    // }

    UnloadFont(font);
    CloseWindow();
}