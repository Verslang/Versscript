# Project 37: Student Grade System

A comprehensive student grade management system with report cards, GPA calculation, rankings, and statistics.

## What You'll Learn

- Data management with JSON persistence
- Statistical calculations (average, min, max)
- Sorting algorithms (bubble sort for ranking)
- Visual bar chart rendering in terminal

## How It Works

### Step 1: Student Records
Each student has a name and an array of grades. Grades contain a subject name and a numeric score (0-100).

### Step 2: GPA Calculation
Scores are converted to letter grades using standard US grading scale (A=93+, B=83+, C=73+, etc.), then mapped to GPA values (A=4.0, B=3.0, etc.).

### Step 3: Report Cards
Visual report cards show each subject with a progress bar (`█░`), plus the overall average, letter grade, and GPA.

### Step 4: Rankings
Students are sorted by average score using bubble sort to display a class leaderboard.

## Commands

| Command | Description |
|---------|-------------|
| `add` | Register a new student |
| `grade` | Record a grade (subject + score) |
| `report` | Generate a visual report card |
| `list` | List all students with averages |
| `top` | Show class leaderboard |
| `stats` | View class-wide statistics |
| `remove` | Remove a student |

## Modules Used

- **file** — Read/write student data
- **json** — Serialize student records
- **math** — Rounding, floor for bar charts
- **string** — Formatting, padding, repetition

## Challenge

- Add weighted grades (exams worth more than homework)
- Add grade categories (homework, exams, projects)
- Export report cards to HTML format
