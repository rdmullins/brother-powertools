# brother PowerTools
Interactive shell comprising a suite of Linux-based tools that work well with the Brother Super PowerNote word processor laptop. Requires connection from the PowerNote to a Linux desktop or laptop (or Raspberry Pi) via a null-modem cable. Tested and developed in Linux Mint on an HP laptop with a USB to serial adapter. (This project is NOT affiliated in any way with the Brother corporation; it is merely a fan contribution in hopes of extending the life of the PowerNote word processor series).

# Main Menu
1. Applications
    - File Transfer
    - Recipe Search
    - Recipe Browser
2. Internet
    - Wikipedia Search
    - Wiktionary
    - Project Gutenberg Search
    - Internet History Sourcebooks
    - NPR News
    - Infokat (University of Kentucky Library catalog)
    - Gopher
    - BBSes
        - Private Heaven II BBS
        - Level29 BBS
        - Particles! BBS
        - Compuserve
    - AI Chat
3. Games
    - Adventure
        - Refer to in-game instructions.
    - Star Trek
        - The original 1973 program by Mike Mayfield, running on an emulated HP2100 computer system. PowerTools handles all interfacing with the emulated timeshare system. Refer to in-game instructions for gameplay.
    - Hunt the Wumpus
        - Refer to in-game instructions.
    - Oregon Trail
        - The original mainframe-era of the classic game, optimized for teletype play.
    - Zork
        - Refer to in-game instructions.
    - Quiz
        - Part of the BDSGames package. Refer to the package's documentation for ways to extend the game and create your own quizzes.
    - Textle
        - Textle is a text-only version of the popular five-letter six-turn guessing game.
    - Dopewars
        - You have thirty days to build your empire by strategic buying and selling.
    - 2048
        - Custom-built for PowerTools. A text-only implementation of the sliding tile game.
4. BASIC
5. Weather
    - Current Conditions
    - Extended Forecast
    - Change Location
    - Refresh
6. Email
7. Library 
    - Catalog
    - Bibliography
    - Research Notes
8. NPR News

# File Transfer
Allows the user to recieve plain-text files from the Linux host for use in word-processing. File name is specified, the brother unit is placed in recieve mode, and the file is transmitted over the existing serial connection. This module is integrated into several other parts of PowerTools, including Wikipedia and the recipe browser.

# Internet
A selection of internet utilities suited for the brother's teletype display.
- Wikipedia
-- The user specifies an article title and it is retrieved in plain text form. The user then specifies the amount of free space on the brother and the resultant plain text file is split into sections of that size, which can then be transferred to the brother's memory for printing, use in word processing or saved to disk.
- Wiktionary
-- Same functionality as Wikipedia; user can look up a word and then send the definition(s) to the brother as a WP file.
- Project Gutenberg
-- User can search the Project Gutenberg e-text archives for a title, select the title for download, and PowerTools will split it into individual WP files the same size as the brother's free memory for priting or saving to disk.
- Internet History Sourcebook
-- Collection of public-domain plain text historical documents.
- NPR News
-- Utilizes NPR's plain-text news service to list the current top 15 news stories, which can also be read on-screen.
- Infokat -- The University of Kentucky's library card catalog system.
- Gopher -- Collection of Gopher utilities for searching and interacting with Gopherspace.
- BBSes -- static links to several modern BBSes:
    - Private Heaven II BBS
    - Level29 BBS
    - Particles! BBS
    - Compuserve
- AI Chat -- Requires an API key for ChatGPT (separate subscription)

# Games
- Adventure
- Star Trek
- Hunt the Wumpus
- Oregon Trail
- Zork
- Quiz
- Textle
- Dopewars
- 2048

# BASIC
Launches a full BASIC interpreter. Simple commands can be run in immediate mode or more complex programs can be entered by line and saved to the environment for future loading.

# Email
Custom-built email client tailored to the brother's display and workflow. Utilizes POP email access to Gmail.

NOTE There is some discrepancy between the -help information provided by nmh (the mail handler) and its actual behavior. Natively, 'Backspace' on the Brother PowerNote renders a literal ^H on the mail screen, rather than erasing the character to the immediate left. This is due to the environmental variable accepting a decimal, rather than hexidecimal, code. At the bottom of your .mh_profile file, add prompter: -erase \8 to fix backspacing.

# Library
Functional tracking of books, articles, and other sources both on the collection level and for research use. 

# NPR News
Utilizes NPR's plain-text news service to list the current top 15 news stories, which can also be read on-screen.