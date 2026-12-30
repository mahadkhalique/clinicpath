//clinicpath_gui.cpp: the ClinicPath window (raylib)
//build: g++ clinicpath_gui.cpp -o clinicpath -lraylib
#include <string>
#include <cctype>
#include <cmath>
#include "raylib.h"
#include "clinicpath.cpp"

using namespace std;

//colours: red, green, blue, opacity
const Color PAPER = {226, 234, 244, 255};     //window background
const Color NAVY = {20, 40, 80, 255};         //title bar, headings
const Color SKY = {170, 200, 235, 255};       //small text on the title bar
const Color BLUE_BUTTON = {30, 100, 220, 255}; //Suggest
const Color TEAL = {0, 140, 130, 255};        //chosen gender, active box, bars and %
const Color PALE = {214, 226, 242, 255};      //other buttons, the empty part of a bar
const Color INK = {28, 34, 46, 255};          //normal text
const Color MUTED = {90, 102, 122, 255};      //small labels
const Color BORDER = {160, 176, 200, 255};    //outline of a box that isn't active
const Color ALERT = {200, 40, 40, 255};       //warnings

//the page is drawn 1280 x 720 and then scaled to the window
const int PAGE_WIDTH = 1280;
const int PAGE_HEIGHT = 720;

//the letters are loaded once for each size, because shrinking big letters makes them blurry
const int SIZE_COUNT = 6;
const int SIZES[SIZE_COUNT] = {20, 22, 24, 26, 30, 46};
Font fonts[SIZE_COUNT];

float zoom = 1; //window pixels for one page pixel
Vector2 mouse;  //on the page
bool clicked;

void loadFonts()
{
    for(int i = 0; i < SIZE_COUNT; i++)
    {
        fonts[i] = LoadFontEx("fonts/NotoSans-Regular.ttf", round(SIZES[i] * zoom), 0, 0);
        SetTextureFilter(fonts[i].texture, TEXTURE_FILTER_BILINEAR);
    }
}

void unloadFonts()
{
    for(int i = 0; i < SIZE_COUNT; i++)
    {
        UnloadFont(fonts[i]);
    }
}

//size must be one of SIZES
Font fontFor(int size)
{
    for(int i = 0; i < SIZE_COUNT; i++)
    {
        if(SIZES[i] == size)
        {
            return fonts[i];
        }
    }
    return fonts[0];
}

float widthOf(string text, int size)
{
    return MeasureTextEx(fontFor(size), text.c_str(), size, 0).x;
}

void drawText(string text, float x, float y, int size, Color color)
{
    //start on a whole window pixel, so the letters stay sharp
    Vector2 place = {round(x * zoom) / zoom, round(y * zoom) / zoom};
    DrawTextEx(fontFor(size), text.c_str(), place, size, 0, color);
}

//draws a button; true if it was clicked
bool drawButton(Rectangle box, string text, int size, Color fill, Color textColor)
{
    bool over = CheckCollisionPointRec(mouse, box);
    if(over)
    {
        fill = ColorBrightness(fill, -0.12); //a little darker under the mouse
    }
    DrawRectangleRounded(box, 0.3, 10, fill);
    float textWidth = widthOf(text, size);
    drawText(text, box.x + (box.width - textWidth) / 2, box.y + (box.height - size) / 2, size, textColor);
    return over && clicked;
}

//a box to type in, with a cursor if it is active
void drawTextBox(Rectangle box, string text, bool active)
{
    DrawRectangleRounded(box, 0.2, 10, WHITE);
    if(active)
    {
        DrawRectangleRoundedLinesEx(box, 0.2, 10, 3, TEAL);
        float textWidth = widthOf(text, 26);
        DrawRectangle(box.x + 17 + textWidth, box.y + 14, 2, box.height - 28, TEAL);
    }
    else
    {
        DrawRectangleRoundedLinesEx(box, 0.2, 10, 2, BORDER);
    }
    drawText(text, box.x + 16, box.y + (box.height - 26) / 2, 26, INK);
}

//one row of the left panel: a name, a value on the right, and a bar underneath
void drawBar(string name, string value, double percent, int y)
{
    drawText(name, 45, y, 22, INK);
    float valueWidth = widthOf(value, 22);
    drawText(value, 645 - valueWidth, y, 22, TEAL);
    DrawRectangle(45, y + 28, 600, 12, PALE);
    DrawRectangle(45, y + 28, percent * 6, 12, TEAL); //600 pixels = 100%
}

//writes text on as many lines as it needs; returns the y under the last line
int drawWrapped(string text, int x, int y, int width, Color color)
{
    string line = "";
    string word = "";
    text += " "; //so that the last word ends with a space too
    for(int i = 0; i < text.length(); i++)
    {
        word += text[i];
        if(text[i] == ' ')
        {
            if(line != "" && widthOf(line + word, 20) > width) //no room: start a new line
            {
                drawText(line, x, y, 20, color);
                y += 22;
                line = "";
            }
            line += word;
            word = "";
        }
    }
    drawText(line, x, y, 20, color);
    return y + 22;
}

//draws the 3 most common items, each with its % of the visits; returns the y under them
int drawTally(const Tally &tally, int totalVisits, int y)
{
    for(int i = 0; i < 3 && i < tally.size; i++)
    {
        string name = tally.names[i];
        name = name.substr(0, name.find(", which requires")); //the rest is a long billing rule
        name = name.substr(0, name.find(" (eg,"));            //the rest is a list of examples
        drawText(TextFormat("%.0f%%", tally.counts[i] * 100.0 / totalVisits), 700, y, 20, TEAL);
        y = drawWrapped(name, 760, y, 475, INK) + 3;
    }
    return y;
}

//the right panel
void drawUsual(string note, const Tally &procedures, const Tally &meds, int totalVisits)
{
    drawText("Usually recorded", 700, 347, 30, NAVY);
    drawText(note, 895, 355, 20, MUTED);
    drawText("Procedures", 700, 385, 20, MUTED);
    int y = drawTally(procedures, totalVisits, 410);
    drawText("Medications", 700, y + 5, 20, MUTED);
    drawTally(meds, totalVisits, y + 30);
}

int main()
{
    ChangeDirectory(GetApplicationDirectory()); //so that fonts/ and data/ are found next to the program
    if(!loadVisits("data/sample_visits.csv")) //invented visits
    {
        return 1;
    }

    //all the visits together: shown before Suggest is pressed
    Tally common;
    Tally commonProcedures;
    Tally commonMeds;
    common.size = 0;
    commonProcedures.size = 0;
    commonMeds.size = 0;
    for(int i = 0; i < visitCount; i++)
    {
        addToTally(visits[i].dxName, common);
        tallyList(visits[i].procedures, visits[i].procedureCount, commonProcedures);
        tallyList(visits[i].meds, visits[i].medCount, commonMeds);
    }
    sortTally(common);
    sortTally(commonProcedures);
    sortTally(commonMeds);

    string complaint = "";
    string ageText = "";
    char gender = 'M';
    int activeBox = 0;        //0 = complaint, 1 = age
    string message = "";
    bool hasResults = false;

    const int k = 10;
    int top[k];               //indexes of the k most similar visits, best first
    double percents[k];       //% of the votes for each one's diagnosis

    Tally procedures;         //what was usually done for the first diagnosis
    Tally meds;
    int dxVisits = 0;         //how many past visits had it

    //boxes and buttons: x, y, width, height
    Rectangle fullscreenButton = {1090, 20, 165, 44};
    Rectangle complaintBox = {45, 140, 1190, 58};
    Rectangle ageBox = {45, 242, 110, 58};
    Rectangle maleButton = {185, 242, 140, 58};
    Rectangle femaleButton = {337, 242, 140, 58};
    Rectangle suggestButton = {955, 242, 280, 58};

    SetConfigFlags(FLAG_MSAA_4X_HINT); //smooth edges
    InitWindow(PAGE_WIDTH, PAGE_HEIGHT, "ClinicPath");
    SetTargetFPS(60);
    SetExitKey(KEY_NULL); //Esc leaves full screen instead of closing the program

    loadFonts();
    float fontZoom = zoom; //the zoom the letters were loaded for

    while(!WindowShouldClose())
    {
        //fit the page in the window and put it in the middle
        zoom = min((float)GetScreenWidth() / PAGE_WIDTH, (float)GetScreenHeight() / PAGE_HEIGHT);
        float left = (GetScreenWidth() - PAGE_WIDTH * zoom) / 2;
        float above = (GetScreenHeight() - PAGE_HEIGHT * zoom) / 2;

        if(zoom != fontZoom)
        {
            unloadFonts();
            loadFonts();
            fontZoom = zoom;
        }

        //input
        mouse = {(GetMousePosition().x - left) / zoom, (GetMousePosition().y - above) / zoom};
        clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        bool isFullscreen = IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE);
        bool changeFullscreen = IsKeyPressed(KEY_F11) || (isFullscreen && IsKeyPressed(KEY_ESCAPE));

        if(clicked && CheckCollisionPointRec(mouse, complaintBox))
        {
            activeBox = 0;
        }
        if(clicked && CheckCollisionPointRec(mouse, ageBox))
        {
            activeBox = 1;
        }

        //take every typed character from raylib's queue
        int key = GetCharPressed();
        while(key > 0)
        {
            if(activeBox == 0 && key < 127 && complaint.length() < 80)
            {
                complaint += (char)key;
            }
            else if(activeBox == 1 && key >= '0' && key <= '9' && ageText.length() < 3)
            {
                ageText += (char)key;
            }
            key = GetCharPressed();
        }

        if(IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE))
        {
            if(activeBox == 0 && complaint.length() > 0)
            {
                complaint.pop_back();
            }
            else if(activeBox == 1 && ageText.length() > 0)
            {
                ageText.pop_back();
            }
        }
        if(complaint == "") //a new patient: back to the start page
        {
            hasResults = false;
        }

        //drawing
        BeginDrawing();
        ClearBackground(PAPER);
        DrawRectangle(0, 0, GetScreenWidth(), above + 84 * zoom, NAVY); //title bar, as wide as the window
        BeginMode2D({{left, above}, {0, 0}, 0, zoom});

        drawText("ClinicPath", 45, 18, 46, WHITE);
        drawText(TextFormat("%d patient visits loaded", visitCount), 265, 34, 22, SKY);
        string fullscreenText = "Full screen (F11)";
        if(isFullscreen)
        {
            fullscreenText = "Exit (Esc)";
        }
        if(drawButton(fullscreenButton, fullscreenText, 20, WHITE, NAVY))
        {
            changeFullscreen = true;
        }

        //white panels
        DrawRectangleRounded({20, 100, 1240, 220}, 0.08, 10, WHITE); //the patient
        DrawRectangleRounded({20, 335, 650, 370}, 0.05, 10, WHITE);  //left: diagnoses
        DrawRectangleRounded({680, 335, 580, 370}, 0.05, 10, WHITE); //right: treatment

        //complaint and age
        drawText("Complaint", 45, 110, 22, MUTED);
        drawTextBox(complaintBox, complaint, activeBox == 0);
        drawText("Age", 45, 212, 22, MUTED);
        drawTextBox(ageBox, ageText, activeBox == 1);

        //gender buttons
        drawText("Gender", 185, 212, 22, MUTED);
        Color maleFill = PALE;
        Color maleText = INK;
        Color femaleFill = TEAL;
        Color femaleText = WHITE;
        if(gender == 'M')
        {
            maleFill = TEAL;
            maleText = WHITE;
            femaleFill = PALE;
            femaleText = INK;
        }
        if(drawButton(maleButton, "Male", 24, maleFill, maleText))
        {
            gender = 'M';
        }
        if(drawButton(femaleButton, "Female", 24, femaleFill, femaleText))
        {
            gender = 'F';
        }

        //Suggest: work out the results
        drawText(message, 505, 259, 22, ALERT);
        if(drawButton(suggestButton, "Suggest", 30, BLUE_BUTTON, WHITE))
        {
            string patientWords[15];
            int patientWordCount;
            splitWords(cleanText(complaint), patientWords, patientWordCount);

            if(complaint == "")
            {
                message = "Type a complaint first.";
            }
            else if(ageText == "")
            {
                message = "Type the patient's age.";
            }
            else if(patientWordCount == 0)
            {
                message = "No useful words in the complaint.";
                hasResults = false;
            }
            else
            {
                scoreVisits(patientWords, patientWordCount, stoi(ageText), gender);
                topSimilar(k, top);

                //age and gender alone give at most 0.2, so a best score of 0.2 means no word matched
                if(visits[top[0]].score <= 0.2)
                {
                    message = "No similar past visits found.";
                    hasResults = false;
                }
                else
                {
                    suggestDiagnoses(top, k, percents);
                    sortByPercent(top, percents, k);
                    dxVisits = associated(visits[top[0]].dxName, procedures, meds);
                    message = "";
                    hasResults = true;
                }
            }
        }

        if(hasResults)
        {
            //left: one bar for each diagnosis, at most 5
            drawText("Suggested diagnoses", 45, 347, 30, NAVY);
            for(int i = 0; i < 5; i++)
            {
                if(percents[i] > 0)
                {
                    drawBar(visits[top[i]].dxName, TextFormat("%.0f%%", percents[i]), percents[i], 393 + i * 61);
                }
            }

            //right: what was usually done for the first one
            drawUsual(TextFormat("for the first diagnosis (%d past visits)", dxVisits), procedures, meds, dxVisits);
        }
        else
        {
            //left: the most common diagnoses in the file
            drawText("Most common diagnoses", 45, 347, 30, NAVY);
            for(int i = 0; i < 5 && i < common.size; i++)
            {
                drawBar(common.names[i], TextFormat("%d visits", common.counts[i]), common.counts[i] * 100.0 / common.counts[0], 393 + i * 61);
            }

            //right: what was usually done in all the visits
            drawUsual(TextFormat("in all %d past visits", visitCount), commonProcedures, commonMeds, visitCount);
        }

        EndMode2D();
        EndDrawing();

        if(changeFullscreen)
        {
            ToggleBorderlessWindowed();
        }
    }

    unloadFonts();
    CloseWindow();
    return 0;
}
