# management_system2 (C++)

A menu-driven hotel management project built with C++17, object-oriented programming,
STL vectors, and file handling. It is suitable as a starting point for a college project.

## Features

- Admin login
- Room inventory: view, add, update, delete
- Guest registration, listing, and search
- Room reservations with date-overlap validation
- Check-in, check-out, and cancellation
- Restaurant food orders
- Invoice generation with 5% GST
- Cash, UPI, card, and bank-transfer payment records
- Hotel summary and collected-revenue report
- Persistent storage in `data/hotel_data.txt`

## Requirements

- C++17 compiler (GCC 8+, Clang 7+, or recent MSVC)
- No third-party libraries

## Build and run

### Linux / macOS

```bash
g++ -std=c++17 -Wall -Wextra -pedantic src/main.cpp -o hotel
./hotel
```

### Windows (MinGW)

```bash
g++ -std=c++17 -Wall -Wextra -pedantic src/main.cpp -o hotel.exe
hotel.exe
```

### CMake

```bash
cmake -S . -B build
cmake --build build
```

Run the executable from the project root directory. The program stores data in
`data/hotel_data.txt`, so keep the `data` folder and run from the repository root.

## Demo admin login

- Username: `admin`
- Password: `admin123`

Change these demo credentials in `src/main.cpp` before presenting the project.
This is a classroom demonstration login, not production-grade authentication.

## Date format

Enter dates as `YYYY-MM-DD`, for example `2026-12-05`.
The checkout date is exclusive, so a new guest may check in on the previous guest's
checkout date.

## Project structure

```text
HotelManagementSystem/
├── src/
│   └── main.cpp
├── data/
│   └── .gitkeep
├── CMakeLists.txt
├── .gitignore
└── README.md
```

## Important project notes

- This is a console-based academic prototype, not a production hotel reservation platform.
- Payment records are simulated; the program does not connect to a bank, UPI provider,
  or payment gateway.
- GST is configured as a simple 5% demonstration rate. Confirm the applicable tax
  treatment with your instructor before using real-world rates.
- Date validation checks calendar validity and booking overlap. It does not enforce
  real-time check-in dates or calculate late checkout fees.
- The data file is plain text. Do not store real guest personal information in this
  academic demo.
