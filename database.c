#include"database.h"

void hash_initialise(Hash_t *hash_t)
{
    /*
    ============================================================================
    Function    : hash_initialise
    Description : Initializes all 27 buckets of the hash table to their
                corresponding indices and sets every bucket head to NULL.

    Logic :
    1. Iterates i from 0 to 26.
    2. Assigns hash_t[i].index = i.
    3. Sets hash_t[i].link = NULL.

    Benefit : Guarantees a clean, deterministic initial state for all hash
            buckets before database creation or restoration.

    Parameters :
    hash_t - Pointer to the 27-element Hash_t array.

    Return : void
    ============================================================================
    */
    for(int i=0;i<27;i++)
    {
        hash_t[i].index=i;
        hash_t[i].link=NULL;
    }
}

Status select_operation(Database_info *database_info)
{
    /*
    ============================================================================
    Function    : select_operation
    Description : Runs the interactive menu loop, validates user selections,
                enforces database state rules, and dispatches operations.

    Logic :
    1. Initializes create_flag and update_flag to 0.
    2. Displays the 6-option menu and reads the user's integer choice via
    scanf(" %d", &choice).
    3. Exits on EOF and clears stdin on non-integer or trailing garbage input.
    4. Dispatches the selected case:
    - Case 1 (Create)  : Blocks duplicate creation or empty f_head; calls
                            create_database() and sets create_flag = 1.
    - Case 2 (Display) : Guards against empty database; calls
                            display_database().
    - Case 3 (Search)  : Guards against empty database; calls
                            search_database().
    - Case 4 (Update)  : Blocks if already created or updated; calls
                            update_database(). On failure, rolls back using
                            cleanup_database() and cleanup_restored_files().
    - Case 5 (Save)    : Guards against empty database; calls
                            save_database().
    - Case 6 (Exit)    : Exits immediately if database is empty; otherwise
                            prompts (Y/N) to save before exit, retrying on
                            invalid input or failed save.
    5. Repeats until choice == 6.

    Benefit : Centralizes control flow, input sanitization, state-transition
            protection, and safe exit handling in one menu driver.

    Parameters :
    database_info - Pointer to the central Database_info structure.

    Return : Status
    SUCCESS - Menu loop terminated normally.
    ============================================================================
    */
    int ch,choice,create_flag=0,update_flag=0;
    char save;
    do
    {
        printf("\n***** OPERATION MENU *****\n\n");
        printf("1. Create database\n");
        printf("2. Display database\n");
        printf("3. Search database\n");
        printf("4. Update database\n");
        printf("5. Save database\n");
        printf("6. Exit\n");
        printf("Enter you'r choice : ");
        int ret = scanf(" %d", &choice);
        if (ret == EOF)
        {
            printf("\nEOF detected. Exiting without saving !!\n");
            return FAILURE;
        }
        if (ret != 1)
        {
            printf("\nInvalid input !!\n\n");
            while ((ch = getchar()) != '\n' && ch != EOF);
            continue;
        }
        ch = getchar();
        if (ch != '\n' && ch != EOF)
        {
            printf("\nInvalid input !!\n\n");

            while ((ch = getchar()) != '\n' && ch != EOF);
            continue;
        }
        switch(choice)
        {
            case 1:
                if(create_flag==1)
                {
                    printf("\nDatabase Already created, can't do another one !! \n");
                    break;
                }
                if(database_info->f_head==NULL)
                {
                    printf("No other files are found for creating database !!2\n");
                    break;
                }
                create_database(database_info);
                create_flag=1;
                break;
            
            case 2:
                if (create_flag == 0 && update_flag == 0)
                {
                    printf("\nDatabase is empty, nothing to display !!\n");
                    break;
                }
                display_database(database_info);
                break;

            case 3:
                if (create_flag == 0 && update_flag == 0)
                {
                    printf("\nDatabase is empty, nothing to search !!\n");
                    break;
                }
                search_database(database_info);
                break;

            case 4:
                if(create_flag==1)
                {
                    printf("\nDatabase Already created, can't update from backup file !! \n");
                    break;
                }
                else if(update_flag==1)
                {
                    printf("\nDatabase Already updated from backup file, can't do another one !! \n");
                    break;
                }
                if (update_database(database_info) == SUCCESS)
                    update_flag = 1;
                else
                {
                    display_warning("Updating failed","");
                    cleanup_database(database_info);
                    cleanup_restored_files(database_info);
                }
                break;

            case 5:
                if (create_flag == 0 && update_flag == 0)
                {
                    printf("\nDatabase is empty, nothing to save !!\n");
                    break;
                }
                if(save_database(database_info)== FAILURE)
                    display_warning("Saving failed","");
                break;

            case 6:
                if (create_flag == 0 && update_flag == 0)
                {
                    printf("\nExiting...\n");
                    return SUCCESS;
                }
                again:
                printf("\nYou are going to exit -> do you want to save the changes before exit?\n");
                printf("\nEnter (YES -Y or NO -N) : ");
                ret = scanf(" %c", &save);
                if (ret == EOF)
                {
                    printf("\nEOF detected. Exiting without saving !!\n");
                    return SUCCESS;
                }
                ch = getchar();
                if (ch != '\n' && ch != EOF)
                {
                    printf("\nINVALID INPUT !!\n");
                    while ((ch = getchar()) != '\n' && ch != EOF);
                    goto again;
                }
                if (save == 'Y' || save == 'y')
                {
                    if (save_database(database_info) == SUCCESS)
                        return SUCCESS;
                    goto again;
                }
                else if (save == 'N' || save == 'n')
                {
                    printf("\nExit without saving changes !!\n");
                    return SUCCESS;
                }
                else
                {
                    printf("\nINVALID INPUT !!\n");
                    goto again;
                }
                break;

            default :
                printf("\nInvalid input , Try again !!\n");

        }
    }while(choice!=6);
    return SUCCESS;
}

Status create_database(Database_info *database_info)
{
    /*
    ============================================================================
    Function    : create_database
    Description : Reads every file remaining in database_info->f_head, extracts
                words, hashes each word, and populates the inverted index.

    Logic :
    1. Traverses the f_head linked list node by node.
    2. Opens each file in read mode; if fopen() fails, emits a warning and
    skips to the next file.
    3. Sets database_info->f_name to the current file name and calls
    get_word() in a loop until END_OF_FILE.
    4. Computes the hash bucket index from word[0]:
    - 'A'..'Z' -> word[0] % 'A' (0..25)
    - 'a'..'z' -> word[0] % 'a' (0..25)
    - Otherwise -> 26
    5. If hash_t[index].link is NULL, inserts a new Main and Sub Node via
    create_main_and_sub_node(); otherwise resolves insertion/update via
    match_word_create_mnode().
    6. Closes each file after reading and displays a completion progress bar.

    Benefit : Builds the complete in-memory inverted index across all pending
            files with O(1) bucket selection per word.

    Parameters :
    database_info - Pointer to Database_info containing f_head and hash_t.

    Return : Status
    SUCCESS - All available files were processed and indexed.
    ============================================================================
    */
    char word[WORD_SIZE];
    FILE *fptr;
    F_name_node *f_name_head=database_info->f_head;
    while(f_name_head)
    {
        fptr=fopen(f_name_head->f_name,"r");
        if (fptr == NULL)
        {
            display_warning("Unable to open file during creation", f_name_head->f_name);
            f_name_head = f_name_head->link;
            continue;
        }
        printf("File_name :- %s",f_name_head->f_name);
        database_info->f_name=f_name_head->f_name;
        while(get_word(word,fptr)!=END_OF_FILE)
        {

            database_info->word=word;
            int index;
            if(word[0]>='A' && word[0]<='Z')
                index=word[0]%'A';
            else if(word[0]>='a' && word[0]<='z')
                index=word[0]%'a';
            else
                index=26;
            //printf("%s - %d\n",word,index);
            //printf("%d - %s\n",word[0],word);
            database_info->index=index;
            if(database_info->hash_t[index].link==NULL)
                database_info->hash_t[index].link=create_main_and_sub_node(database_info);
            else
                match_word_create_mnode(database_info);    
        }
        printf("- Done\n");
        fclose(fptr);
        f_name_head=f_name_head->link;
    }
    printf("\n");
    for(int i=0;i<=100;i++)
    {
        printf("creating database........%d%%\r",i);
        usleep(10000);
        fflush(stdout);
    }
    printf("\n\nDatabase successfully created \n");
    return SUCCESS;
}

Status match_word_create_mnode(Database_info *database_info)    
{
    /*
    ============================================================================
    Function    : match_word_create_mnode
    Description : Searches a non-empty hash bucket for the current word
                (case-insensitively) and either updates its file list or
                appends a new Main Node at the end of the bucket chain.

    Logic :
    1. Starts traversal at m_temp = hash_t[database_info->index].link.
    2. Walks through the chain while m_temp->mlink is non-NULL, comparing
    m_temp->word with database_info->word using strcasecmp().
    3. If a match is found, delegates file-count updating to
    match_file_name_create_snode() and returns SUCCESS.
    4. Checks the final node after the loop; if it matches, calls
    match_file_name_create_snode(), otherwise appends a new node via
    create_main_and_sub_node().

    Benefit : Prevents duplicate Main Nodes for the same word regardless of
            letter casing while handling hash collisions via chaining.

    Parameters :
    database_info - Pointer to Database_info holding the target index, word,
                    and current file name.

    Return : Status
    SUCCESS - Word was matched and updated or newly appended to the bucket.
    ============================================================================
    */  
    M_node *m_temp=database_info->hash_t[database_info->index].link;
    while(m_temp->mlink)
    {
        if(strcasecmp(m_temp->word,database_info->word)==0)
        {
            match_file_name_create_snode(database_info,m_temp);
            return SUCCESS;
        }
        m_temp=m_temp->mlink;  
    }
    if(strcasecmp(m_temp->word,database_info->word)==0)
        match_file_name_create_snode(database_info,m_temp);
    else
        m_temp->mlink=create_main_and_sub_node(database_info);
    return SUCCESS;
}

Status match_file_name_create_snode(Database_info *database_info,M_node *m_node)
{
    /*
    ============================================================================
    Function    : match_file_name_create_snode
    Description : Searches a Main Node's Sub Node list for the current file
                name; increments word_count if found, or appends a new
                Sub Node and increments file_count if not found.

    Logic :
    1. Starts traversal at s_temp = m_node->slink.
    2. Walks through the chain while s_temp->link is non-NULL, comparing
    s_temp->f_name with database_info->f_name using strcmp().
    3. If a match is found, increments s_temp->word_count and returns
    DUPLICATE.
    4. Checks the last Sub Node; if it matches, increments word_count and
    returns DUPLICATE.
    5. Otherwise appends a new Sub Node via create_sub_node() and increments
    m_node->file_count.

    Benefit : Accurately tracks per-file word frequencies and distinct file
            counts without duplicating file entries under a word.

    Parameters :
    database_info - Pointer to Database_info holding the active f_name.
    m_node        - Pointer to the matched Main Node whose Sub Nodes are updated.

    Return : Status
    DUPLICATE - File entry already existed and its word_count was incremented.
    SUCCESS   - New Sub Node was appended and file_count was incremented.
    ============================================================================
    */
    S_node *s_temp=m_node->slink;
    while(s_temp->link)
    {
        if(strcmp(s_temp->f_name,database_info->f_name)==0)
        {
            (s_temp->word_count)++;
            return DUPLICATE;
        }
        s_temp=s_temp->link;  
    } 
    if(strcmp(s_temp->f_name,database_info->f_name)==0)
    {
        (s_temp->word_count)++;
        return DUPLICATE;
    }
    else
    {
        s_temp->link=create_sub_node(database_info);
        (m_node->file_count)++;
    }
    return SUCCESS;
}

M_node *create_main_and_sub_node(Database_info *database_info)
{
    /*
    ============================================================================
    Function    : create_main_and_sub_node
    Description : Allocates and initializes a new Main Node for a word along
                with its initial Sub Node for the current file.

    Logic :
    1. Allocates memory for M_node using malloc(); terminates with an error
    if allocation fails.
    2. Sets file_count = 1, copies database_info->word into m_new->word,
    and initializes mlink = NULL.
    3. Calls create_sub_node() to create and attach the first S_node to
    m_new->slink.
    4. Returns the newly created M_node pointer.

    Benefit : Encapsulates atomic creation of a valid Main Node + Sub Node
            pair so no Main Node is ever created without a file entry.

    Parameters :
    database_info - Pointer to Database_info containing word and f_name.

    Return : M_node *
    Pointer to the newly allocated and initialized Main Node.
    ============================================================================
    */
    M_node *m_new=malloc(sizeof(M_node));
    if(!m_new)
    {
        display_comerror("Dynamic memory allocation failed");
        exit(FAILURE);
    }
    m_new->file_count=1;
    strcpy(m_new->word,database_info->word);
    m_new->mlink=NULL;
    m_new->slink=create_sub_node(database_info);
    return m_new;
}

S_node *create_sub_node(Database_info *database_info)
{
    /*
    ============================================================================
    Function    : create_sub_node
    Description : Allocates and initializes a new Sub Node recording the
                current file name with an initial word_count of 1.

    Logic :
    1. Allocates memory for S_node using malloc(); terminates with an error
    if allocation fails.
    2. Assigns s_new->f_name = database_info->f_name.
    3. Sets s_new->word_count = 1 and s_new->link = NULL.
    4. Returns the newly allocated S_node pointer.

    Benefit : Reuses the existing file name string pointer without redundant
            copying during database creation.

    Parameters :
    database_info - Pointer to Database_info containing the current f_name.

    Return : S_node *
    Pointer to the newly allocated and initialized Sub Node.
    ============================================================================
    */
    S_node *s_new=malloc(sizeof(S_node));
    if(!s_new)
    {
        display_comerror("Dynamic memory allocation failed");
        exit(FAILURE);
    }
    s_new->f_name = database_info->f_name;
    s_new->word_count=1;
    s_new->link=NULL;
    return s_new;
}

Status get_word(char *word, FILE *fptr)
{
    /*
    ============================================================================
    Function    : get_word
    Description : Extracts the next whitespace-delimited word from an open
                file stream into a caller-provided buffer.

    Logic :
    1. Reads characters using int ch = fgetc(fptr), skipping all leading
    whitespace (' ', '\n', '\t', '\r').
    2. If EOF is encountered before any word character is read, returns
    END_OF_FILE.
    3. Copies characters into word[] until the next whitespace character or
    EOF is reached.
    4. Checks i > 254 on every character to prevent overflowing the 256-byte
    word buffer; terminates with an error if exceeded.
    5. Null-terminates word[] and returns SUCCESS (ensuring the final word
    at EOF without a trailing newline is still returned and indexed).

    Benefit : Safely tokenizes files with irregular spacing, blank lines,
            CRLF endings, or missing trailing newlines without losing the
            last word or overflowing buffers.

    Parameters :
    word - Destination character buffer (minimum WORD_SIZE bytes).
    fptr - Open FILE stream positioned within the input text file.

    Return : Status
    SUCCESS     - A word was successfully extracted into word.
    END_OF_FILE - No further words remain in the file.
    ============================================================================
    */
    int i = 0;
    int ch;

    // Skip any leading whitespace
    while ((ch=fgetc(fptr)) == ' ' || ch=='\n' || ch=='\t' || ch=='\r' );

    // If we hit EOF before reading any word, we're done
    if (ch == EOF)
        return END_OF_FILE;

    // Read characters until the next whitespace or EOF
    do
    {
        if (i>254)
        {
            display_comerror("Buffer overflow detected while reading file");
            exit(FAILURE);
        }
        word[i++]=ch;
        ch = fgetc(fptr);
    } while (ch != ' ' && ch!='\n' && ch!='\t' && ch!='\r' && ch!=EOF);

    word[i] = '\0';
    return SUCCESS;
}

Status display_database(Database_info *database_info)
{
    /*
    ============================================================================
    Function    : display_database
    Description : Displays the entire contents of the 27-bucket hash table
                in a structured tabular format.

    Logic :
    1. Prints the table header row and horizontal separator line.
    2. Iterates i from 0 to 26 across database_info->hash_t.
    3. For every non-empty bucket, traverses the M_node chain and calls
    display_mnode() for each word entry.

    Benefit : Provides a clear, sorted-by-bucket view of every indexed word
            and its file-level distribution.

    Parameters :
    database_info - Pointer to Database_info containing hash_t.

    Return : Status
    SUCCESS - Entire hash table was traversed and displayed.
    ============================================================================
    */
    printf("\n%-5s   %-30s   %-10s   %-30s   %-14s\n\n","INDEX","WORD","FILE_COUNT","FILE_NAME","   WORD_COUNT");
    printf("----------------------------------------------------------------------------------------------------\n");
    for(int i=0;i<27;i++)
    {
        if(database_info->hash_t[i].link!=NULL)
        {
            M_node *m_node=database_info->hash_t[i].link;
            while(m_node)
            {
                display_mnode(m_node,i);
                m_node=m_node->mlink;
            }
        }
    }
    return SUCCESS;
}

void display_mnode(M_node *m_node,int index)
{
    /*
    ============================================================================
    Function    : display_mnode
    Description : Prints one Main Node's bucket index, word, file count, and
                all associated Sub Node file records.

    Logic :
    1. Prints the bucket index, m_node->word, and m_node->file_count.
    2. Traverses m_node->slink calling display_snode() for each file entry.
    3. Prints aligned indentation (":- ") for subsequent Sub Nodes belonging
    to the same word.
    4. Prints a bottom divider line after all Sub Nodes are displayed.

    Benefit : Keeps multi-file word records visually grouped and aligned in
            both Display and Search outputs.

    Parameters :
    m_node - Pointer to the Main Node to print.
    index  - Hash bucket index (0-26) of the Main Node.

    Return : void
    ============================================================================
    */
    printf("%-5d   %-30s   %-10d   :- ",index,m_node->word,m_node->file_count);
    S_node *s_node=m_node->slink;
    while(s_node)
    {
        display_snode(s_node);
        if(s_node->link!=NULL)
            printf("%57s",":- ");
        s_node=s_node->link;
    }
    printf("----------------------------------------------------------------------------------------------------\n");

}

void display_snode(S_node *s_node)
{
    printf("%-30s   %d\n",s_node->f_name,s_node->word_count);
}

Status search_database(Database_info *database_info)
{
    /*
    ============================================================================
    Function    : search_database
    Description : Prompts the user for a search term, computes its hash
                bucket, and displays matching file occurrences if found.

    Logic :
    1. Declares a local zero-initialized buffer word[WORD_SIZE] and assigns
    database_info->word = word.
    2. Reads the search term with fgets(), checking for oversized input and
    stripping the trailing newline.
    3. Computes the hash bucket index from word[0] (0-25 for letters, 26 for
    other characters).
    4. Traverses only hash_t[index].link comparing each m_temp->word against
    the query using strcasecmp().
    5. If matched, prints the header and calls display_mnode(); otherwise
    prints "Word not found !!".

    Benefit : Performs fast case-insensitive lookup by restricting search to
            a single hash bucket rather than scanning the entire database.

    Parameters :
    database_info - Pointer to Database_info containing hash_t.

    Return : Status
    SUCCESS - Search completed (word found or not found).
    FAILURE - User input exceeded WORD_SIZE limit.
    ============================================================================
    */
    int ch;
    char word[WORD_SIZE]={0};
    database_info->word=word;
    printf("Enter the word for search : ");
    if(fgets(database_info->word,WORD_SIZE,stdin) != NULL)
    {
        if (strchr(database_info->word, '\n') == NULL)
        {
            printf("\nINVALID :- Input may be too long!\n\n");
            while ((ch = getchar()) != '\n' && ch != EOF);
            return FAILURE;
        }
        *(strchr(database_info->word, '\n'))='\0';
    }

    if(database_info->word[0]>='A' && database_info->word[0]<='Z')
        database_info->index=database_info->word[0]%'A';
    else if(database_info->word[0]>='a' && database_info->word[0]<='z')
        database_info->index=database_info->word[0]%'a';
    else
        database_info->index=26;

    M_node *m_temp=database_info->hash_t[database_info->index].link;
    printf("\nSearch results :- \n\n");
    while(m_temp)
    {
        if(strcasecmp(m_temp->word,database_info->word)==0)
        {
            printf("\n%-5s   %-25s   %-10s   %-25s   %-14s\n\n","INDEX","WORD","FILE_COUNT","FILE_NAME","   WORD_COUNT");
            printf("-------------------------------------------------------------------------------------------\n");
            display_mnode(m_temp,database_info->index);
            return SUCCESS;
        }
        m_temp=m_temp->mlink;  
    }
    printf("Word not found !!\n");
    return SUCCESS;
}

Status cleanup_database(Database_info *database_info)
{
    /*
    ============================================================================
    Function    : cleanup_database
    Description : Frees all dynamically allocated Main Nodes and Sub Nodes
                across all 27 hash buckets and resets bucket links to NULL.

    Logic :
    1. Iterates i from 0 to 26 across database_info->hash_t.
    2. For each M_node in the bucket, traverses and frees all chained S_node
    entries before advancing and freeing the M_node itself.
    3. Resets hash_t[i].link = NULL for every bucket.

    Benefit : Enables clean rollback of partially loaded hash tables when
            update_database() encounters a corrupted backup file, without
            freeing shared argv or interned file name strings.

    Parameters :
    database_info - Pointer to Database_info containing hash_t.

    Return : Status
    SUCCESS - All hash table nodes were freed and reset.
    ============================================================================
    */
    if (database_info == NULL || database_info->hash_t == NULL)
        return FAILURE;
    for (int i = 0; i < 27; i++)
    {
        M_node *m_curr = database_info->hash_t[i].link;
        while (m_curr)
        {
            S_node *s_curr = m_curr->slink;
            while (s_curr)
            {
                S_node *s_next = s_curr->link;
                free(s_curr);
                s_curr = s_next;
            }
            M_node *m_next = m_curr->mlink;
            free(m_curr);
            m_curr = m_next;
        }
        database_info->hash_t[i].link = NULL;
    }
    return SUCCESS;
}