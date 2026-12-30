# ClinicPath

A C++ program that suggests a diagnosis by looking at similar past clinic visits.
It was my semester project for Fundamentals of Computer Programming at NUST.

![ClinicPath showing the suggested diagnoses for a patient](screenshots/results.png)

You type a complaint and an age, choose a gender and press **Suggest**.
ClinicPath then shows the most likely diagnoses, and the procedures and medications usually recorded for the first one.

**This is a student project, not medical advice.** All the visits in `data/sample_visits.csv` are invented.

## How it works

1. The complaint is cut into keywords. Common words like "and" are ignored, and a plural "s" is removed.
2. Every past visit gets a similarity score: shared words divided by all the different words (Jaccard similarity), plus 0.1 for the same age group and 0.1 for the same gender.
3. The 10 most similar visits vote, and each diagnosis gets a percentage (k-nearest neighbours).
4. The program counts what was usually done in all the visits with the first diagnosis.

## Run it on Linux

You need `g++` and [raylib](https://www.raylib.com/).

```
g++ clinicpath_gui.cpp -o clinicpath -lraylib
./clinicpath
```

Press F11 for full screen and Esc to leave it.

## Files

| File | What it does |
|---|---|
| `clinicpath.cpp` | The logic: loading visits, keywords, similarity, voting |
| `clinicpath_gui.cpp` | The window and `main` |
| `data/sample_visits.csv` | 1380 invented visits |
| `fonts/` | Noto Sans and its license |
