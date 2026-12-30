//clinicpath.cpp: the logic of the program. The window and main are in clinicpath_gui.cpp.
#include <iostream>
#include <string>
#include <fstream>
#include <cctype>

using namespace std;

//one past visit (one row of the CSV)
struct Visit
{
    string visitID;
    string patientID;
    int age;
    char gender;
    string complaint;
    string dxCode;
    string dxName;
    string month;
    double score;                     //similarity to the current patient
    string history[5];                int historyCount;
    string allergies[3];              int allergyCount;
    string currentMeds[5];            int currentMedCount;
    string words[15];                 int wordCount;
    string procedures[4];             int procedureCount;
    string meds[5];                   int medCount;
};

const int MAX_VISITS = 4000; //the file may have fewer
Visit visits[MAX_VISITS];
int visitCount = 0;

//common words that are ignored when complaints are compared
const int STOPWORD_COUNT = 9;
string stopWords[STOPWORD_COUNT] = {"and", "for", "days", "day", "since", "with", "the", "of", "a"};

//a counting table: names[i] was seen counts[i] times
const int MAX_NAMES = 100;
struct Tally
{
    string names[MAX_NAMES];
    int counts[MAX_NAMES];
    int size;
};

bool loadVisits(string fileName);
void splitList(string text, string items[], int &itemCount);

string cleanText(string text);
void splitWords(string text, string words[], int &wordCount);
void addWord(string piece, string words[], int &wordCount);
bool isStopWord(string word);
string stem(string word);

void scoreVisits(string patientWords[], int patientWordCount, int patientAge, char patientGender);
double similarity(string patientWords[], int patientWordCount, int patientAge, char patientGender, const Visit &pastVisit);
int ageGroup(int age);

void topSimilar(int k, int top[]);

void suggestDiagnoses(int top[], int k, double percents[]);
void sortByPercent(int top[], double percents[], int k);

int associated(string dxName, Tally &procedures, Tally &meds);
void tallyList(string items[], int itemCount, Tally &tally);
void addToTally(string item, Tally &tally);
void sortTally(Tally &tally);

//reads the CSV into visits[]; false if the file can't be opened
bool loadVisits(string fileName)
{
    ifstream file(fileName);
    if(!file)
    {
        cout << "Couldn't read " << fileName << endl;
        return false;
    }

    string line;
    getline(file, line); //skip the header

    while(visitCount < MAX_VISITS && getline(file, line))
    {
        //Windows files end each line with \r: remove it or it sticks to the month
        if(line.length() > 0 && line[line.length() - 1] == '\r')
        {
            line.pop_back();
        }

        //cut the line at commas into 13 columns (commas inside "quotes" don't count)
        string columns[13];
        int columnCount = 0;
        string piece = "";
        bool inQuotes = false;

        for(int i = 0; i < line.length(); i++)
        {
            if(line[i] == '"')
            {
                inQuotes = !inQuotes;
            }
            else if(!inQuotes && line[i] == ',')
            {
                columns[columnCount] = piece;
                columnCount++;
                piece = "";
            }
            else
            {
                piece += line[i];
            }
        }

        columns[columnCount] = piece;
        columnCount++;

        visits[visitCount].visitID = columns[0];
        visits[visitCount].patientID = columns[1];
        visits[visitCount].age = stoi(columns[2]);
        visits[visitCount].gender = columns[3][0];
        visits[visitCount].complaint = columns[7];
        visits[visitCount].dxCode = columns[8];
        visits[visitCount].dxName = columns[9];
        visits[visitCount].month = columns[12];

        splitList(columns[4], visits[visitCount].history, visits[visitCount].historyCount);
        splitList(columns[5], visits[visitCount].allergies, visits[visitCount].allergyCount);
        splitList(columns[6], visits[visitCount].currentMeds, visits[visitCount].currentMedCount);
        splitList(columns[10], visits[visitCount].procedures, visits[visitCount].procedureCount);
        splitList(columns[11], visits[visitCount].meds, visits[visitCount].medCount);
        splitWords(cleanText(visits[visitCount].complaint), visits[visitCount].words, visits[visitCount].wordCount);

        visitCount++;
    }
    return true;
}

//cuts "A;B;C" at semicolons into items[]; "None" gives itemCount 0
void splitList(string text, string items[], int &itemCount)
{
    itemCount = 0;
    string piece = "";
    if(text == "None")
    {
        return;
    }

    for(int i = 0; i < text.length(); i++)
    {
        if(text[i] != ';')
        {
            piece += text[i];
        }
        else
        {
            items[itemCount] = piece;
            itemCount++;
            piece = "";
        }
    }
    items[itemCount] = piece;
    itemCount++;
}

//letters -> lowercase, everything else (digits, punctuation) -> a space
string cleanText(string text)
{
    string result;
    for(int i = 0; i < text.length(); i++)
    {
        if (isalpha(text[i]))
        {
            result += tolower(text[i]);
        }
        else
        {
            result += " ";
        }
    }
    return result;
}

//cuts the cleaned text into words at spaces and stores the useful ones in words[]
void splitWords(string text, string words[], int &wordCount)
{
    string piece = "";
    wordCount = 0;
    for(int i = 0; i < text.length(); i++)
    {
        if(text[i] != ' ')
        {
            piece += text[i];
        }
        else
        {
            addWord(piece, words, wordCount);
            piece = "";
        }
    }

    addWord(piece, words, wordCount); //the last word has no space after it
}

//adds piece to words[], unless it is empty, a stop word, already there, or words[] is full
void addWord(string piece, string words[], int &wordCount)
{
    if(piece == "")
    {
        return;
    }
    if(isStopWord(piece))
    {
        return;
    }
    if(wordCount >= 15)
    {
        return;
    }

    string stemmedWord = stem(piece);
    for(int i = 0; i < wordCount; i++)
    {
        if(words[i] == stemmedWord)
        {
            return;
        }
    }

    words[wordCount] = stemmedWord;
    wordCount++;
}

bool isStopWord(string word)
{
    for(int i = 0; i < STOPWORD_COUNT; i++)
    {
        if(word == stopWords[i]) 
        {
            return true;
        }
    }
    return false; 
}

//simple stemming: removes a plural 's' so that "eyes" and "eye" match
string stem(string word)
{
    //short words ("gas") and words ending in "ss" ("redness") are left alone
    if(word.length() > 3 && word[word.length() - 1] == 's' && word[word.length() - 2] != 's')
    {
        word.pop_back();
    }
    return word;
}

//stores each past visit's similarity to the patient in visits[i].score
void scoreVisits(string patientWords[], int patientWordCount, int patientAge, char patientGender)
{
    for(int i = 0; i < visitCount; i++)
    {
        visits[i].score = similarity(patientWords, patientWordCount, patientAge, patientGender, visits[i]);
    }
}

//Jaccard (shared words / all different words) + 0.1 same age group + 0.1 same gender
double similarity(string patientWords[], int patientWordCount, int patientAge, char patientGender, const Visit &pastVisit)
{
    int shared = 0;
    for (int i = 0; i < patientWordCount; i++)
    {
        for (int j = 0; j < pastVisit.wordCount; j++)
        {
            if(patientWords[i] == pastVisit.words[j])
            {
                shared++;
            }
        }
        
    }
    int different = patientWordCount + pastVisit.wordCount - shared; //shared words were counted twice
    if (different == 0) //both empty: avoid dividing by zero
    {
        return 0;
    }
    double score = (double)shared / different;

    if(ageGroup(patientAge) == ageGroup(pastVisit.age))
    {
        score += 0.1;
    }
    if(patientGender == pastVisit.gender)
    {
        score += 0.1;
    }
    return score;
}

//0 = child (0-17), 1 = 18-39, 2 = 40-59, 3 = 60+
int ageGroup(int age)
{
    if(age <= 17)
    {
        return 0;
    }
    else if(age > 17 && age <= 39)
    {
        return 1;
    }
    else if(age > 39 && age <= 59)
    {
        return 2;
    }
    else
    {
        return 3;
    }
}

//fills top[] with the indexes of the k highest-scoring visits, best first
void topSimilar(int k, int top[])
{
    bool picked[MAX_VISITS];
    for(int i = 0; i < visitCount; i++)
    {
        picked[i] = false;
    }

    for(int round = 0; round < k && round < visitCount; round++)
    {
        int best = -1; //-1 = nobody chosen yet
        for(int i = 0; i < visitCount; i++)
        {
            if(picked[i] == true)
            {
                continue;
            }
            else if(best == -1 || visits[i].score > visits[best].score)
            {
                best = i;
            }
        }
        top[round] = best;
        picked[best] = true;
    }
}

//percents[i] = % of the k votes for neighbour i's diagnosis (0 if an earlier neighbour had the same one)
void suggestDiagnoses(int top[], int k, double percents[])
{
    for(int i = 0; i < k; i++)
    {
        string name = visits[top[i]].dxName;
        bool seenBefore = false;
        for (int j = 0; j < i; j++)
        {
            if(visits[top[j]].dxName == name)
            {
                seenBefore = true;
            }
        }
        if(seenBefore)
        {
            percents[i] = 0;
            continue;
        }
        int count = 0;
        for(int j = 0; j < k; j++)
        {
            if(visits[top[j]].dxName == name)
            {
                count++;
            }
        }
        percents[i] = count * 100.0 / k;
    }
}

//bubble sort, biggest % first; top[] is swapped too, so both stay matched
void sortByPercent(int top[], double percents[], int k)
{
    for(int i = 0; i < k - 1; i++)
    {
        for(int j = 0; j < k - 1 - i; j++)
        {
            if(percents[j] < percents[j + 1])
            {
                double tempPercent = percents[j];
                percents[j] = percents[j + 1];
                percents[j + 1] = tempPercent;

                int tempTop = top[j];
                top[j] = top[j + 1];
                top[j + 1] = tempTop;
            }
        }
    }
}

//counts the procedures and medications of every past visit with this diagnosis, most common first
//returns how many visits had the diagnosis
int associated(string dxName, Tally &procedures, Tally &meds)
{
    procedures.size = 0;
    meds.size = 0;
    int dxVisits = 0;
    for(int i = 0; i < visitCount; i++)
    {
        if(visits[i].dxName == dxName)
        {
            dxVisits++;
            tallyList(visits[i].procedures, visits[i].procedureCount, procedures);
            tallyList(visits[i].meds, visits[i].medCount, meds);
        }
    }
    sortTally(procedures);
    sortTally(meds);
    return dxVisits;
}

//adds one visit's list to the tally; an item repeated in the same visit counts once
void tallyList(string items[], int itemCount, Tally &tally)
{
    for(int i = 0; i < itemCount; i++)
    {
        bool seenBefore = false;
        for(int j = 0; j < i; j++)
        {
            if(items[j] == items[i])
            {
                seenBefore = true;
            }
        }
        if(!seenBefore)
        {
            addToTally(items[i], tally);
        }
    }
}

//adds 1 to item's count, or adds the item if it is new
void addToTally(string item, Tally &tally)
{
    for(int i = 0; i < tally.size; i++)
    {
        if(tally.names[i] == item)
        {
            tally.counts[i]++;
            return;
        }
    }
    if(tally.size >= MAX_NAMES)
    {
        return;
    }
    tally.names[tally.size] = item;
    tally.counts[tally.size] = 1;
    tally.size++;
}

//selection sort, biggest count first
void sortTally(Tally &tally)
{
    for(int i = 0; i < tally.size - 1; i++)
    {
        int best = i;
        for(int j = i + 1; j < tally.size; j++)
        {
            if(tally.counts[j] > tally.counts[best])
            {
                best = j;
            }
        }
        string tempName = tally.names[i];
        tally.names[i] = tally.names[best];
        tally.names[best] = tempName;

        int tempCount = tally.counts[i];
        tally.counts[i] = tally.counts[best];
        tally.counts[best] = tempCount;
    }
}
