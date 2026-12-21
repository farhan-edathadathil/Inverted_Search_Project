/*

NAME : FARHAN E
ID   : 26018_199
DATE : 21/12/2026

============================================================================
Project Name : INVERTED SEARCH

Description :
This project implements an Inverted Search engine in C to index words
from multiple text files into an in-memory Hash Table and support fast
word lookup, tabular display, backup persistence, and database recovery.

Each word is hashed into a 27-bucket hash table (indices 0-25 for
alphabetic characters A-Z / a-z case-insensitively, and index 26 for
digits and special characters). Collisions within each bucket are
resolved via separate chaining using Main Nodes (M_node) for unique
words and nested Sub Nodes (S_node) tracking each file name and word
occurrence count.

Supported Operations :
1. Create Database  - Indexes words from all validated input .txt files.
2. Display Database - Prints all indexed words, file counts, file names,
                      and word counts in formatted tabular layout.
3. Search Database  - Looks up a word case-insensitively via hash bucket
                      traversal and displays its file-wise occurrences.
4. Update Database  - Restores an existing database from a backup .txt
                      file and removes already-indexed files from the
                      pending file list before subsequent creation.
5. Save Database    - Serializes the hash table into a backup .txt file.
6. Exit             - Prompts to save unsaved changes before exiting.

Working Logic :
1. Receives one or more input .txt file names through command-line
   arguments and verifies that at least one argument is provided.

2. Initializes the 27-bucket hash table using hash_initialise() and
   validates each CLI file via file_validation(), storing valid unique
   files in the f_head linked list.

3. Launches select_operation() to present an interactive menu with state
   flags (create_flag, update_flag) enforcing operation ordering.

4. Create Database reads each remaining file in f_head word by word
   using get_word(), hashes the first character to index 0-26, and
   inserts or updates the corresponding Main Node and Sub Node.

5. Display Database traverses all 27 hash buckets and displays every
   Main Node along with its chained Sub Nodes.

6. Search Database reads a query word from stdin, hashes its first
   character, and searches only the matching hash bucket using
   case-insensitive comparison (strcasecmp).

7. Update Database validates and parses a backup file formatted as:
   #<index> <word> <file_count> <file1> <count1> ...#
   It interns unique restored file names in restored_f_head via
   store_filename(), rolls back cleanly on format errors, and strips
   restored file names from f_head on success so Create will not
   re-index them.

8. Save Database validates the destination .txt file name and writes
   every populated bucket entry into the backup file using save_mnode().

9. Exit checks whether data exists and prompts the user (Y/N) to save
   changes before terminating.

Edge Cases & Solutions Handled :
- CLI File Validation :
  * Rejects missing arguments, non-.txt extensions, bare ".txt" names,
    non-existent files, empty (0-byte) files, and case-insensitive
    duplicate file arguments.
  * Terminates gracefully if all provided file arguments are invalid.
- Word Parsing & Special Characters :
  * Skips leading/consecutive whitespace (' ', '\n', '\t', '\r').
  * Properly captures the final word before EOF even when no trailing
    newline is present.
  * Guards against >255-character words to prevent buffer overflow.
  * Uses space-delimited backup records so words containing punctuation
    (such as "^^" or ';') do not break backup parsing.
- Backup Integrity & Memory Optimization :
  * Validates '#' delimiters, hash index range (0-26), file_count >= 1,
    word_count >= 1, bounded %255s field reads, CRLF ('\r\n') line
    endings, blank lines, and empty backup files.
  * Interns unique backup file names in restored_f_head so multiple
    Sub Nodes share one allocated copy per file name, reducing heap
    usage.
  * Rolls back partially loaded nodes and interned file names via
    cleanup_database() and cleanup_restored_files() if backup parsing
    fails, keeping f_head untouched.
- Menu & Input Safety :
  * Clears trailing characters from stdin on invalid menu or prompt
    input and exits cleanly on EOF (Ctrl+D).
  * Prevents creating twice, updating twice, updating after creation,
    or displaying/searching/saving an empty database.
  * Checks fopen() failures during creation if a file becomes
    unavailable after initial validation.
  * Retries the exit prompt if save-before-exit fails.

Output :
Displays validated files on startup, formatted tables for Display and
Search operations, progress feedback for Create/Update/Save, and
standardized [WARNING] / [ERROR] messages for invalid inputs or files.

Sample Output :

$ ./a.out f.txt f1.txt f2.txt
f.txt f1.txt f2.txt - these files are valid

***** OPERATION MENU *****

1. Create database
2. Display database
3. Search database
4. Update database
5. Save database
6. Exit
Enter you'r choice : 1
File_name :- f.txt- Done
File_name :- f1.txt- Done
File_name :- f2.txt- Done

creating database........100%

Database successfully created

Enter you'r choice : 2

INDEX   WORD                             FILE_COUNT   FILE_NAME                           WORD_COUNT

----------------------------------------------------------------------------------------------------
0       Allen                            1            :- f.txt                            1
----------------------------------------------------------------------------------------------------
7       hello                            3            :- f.txt                            1
                                                      :- f1.txt                           2
                                                      :- f2.txt                           1
----------------------------------------------------------------------------------------------------
26      ^^                               1            :- f1.txt                           1
----------------------------------------------------------------------------------------------------

Data Structures :
F_name_node :
Singly linked list node storing a validated or restored file name
pointer (f_name) and next link.

S_node (Sub Node) :
Stores a file name pointer (f_name), word occurrence count (word_count)
for that file, and next Sub Node link.

M_node (Main Node) :
Stores a unique word (word[WORD_SIZE]), total file_count containing
that word, next Main Node link (mlink), and Sub Node head link (slink).

Hash_t :
Represents one bucket in the 27-element hash table, storing its bucket
index (0-26) and head pointer (link) to the M_node chain.

Database_info :
Central context structure holding f_head, restored_f_head, hash_t
pointer, and active working fields (f_name, word, index).

============================================================================
*/

#include"database.h"

int main(int argc,char **argv)
{
    /*
    ============================================================================
    Function    : main
    Description : Entry point of the Inverted Search application. Validates
                command-line file arguments, initializes the hash table,
                and launches the interactive operation menu.

    Logic :
    1. Checks whether argc < 2; if so, reports an error and returns FAILURE.
    2. Zero-initializes Database_info, declares the 27-bucket Hash_t array,
    links it to database_info.hash_t, and calls hash_initialise().
    3. Loops through argv[1..argc-1] and validates each file via
    file_validation(), building the database_info.f_head list.
    4. If no valid files remain (f_head == NULL), displays an error and
    returns FAILURE.
    5. Prints all validated file names and invokes select_operation().
    6. Returns SUCCESS when menu execution finishes.

    Benefit : Ensures only valid, non-empty, unique text files enter the
            indexing workflow before starting interactive operations.

    Parameters :
    argc - Count of command-line arguments.
    argv - Array of command-line argument strings containing input file names.

    Return : int
    SUCCESS - Program completed normally.
    FAILURE - Missing arguments or no valid input files were provided.
    ============================================================================
    */
    if(argc<2)
    {
        display_comerror("Not enough argument");
        return FAILURE;
    }

    Database_info database_info={NULL};
    Hash_t hash_table[27];
    database_info.hash_t=hash_table;
    hash_initialise(hash_table);

    for(int i=1;i<argc;i++)
    {
        file_validation(argv[i],&(database_info.f_head));
    }

    if(database_info.f_head == NULL)
    {
        display_comerror("All file name arguments are invalid");
        return FAILURE;
    }
    F_name_node *temp=database_info.f_head;
    while(temp)
    {
        printf("%s ",temp->f_name);
        temp=temp->link;
    }
    printf("- these files are valid\n");
    select_operation(&database_info);
    cleanup_all(&database_info);
    return SUCCESS;
}