#include "database.h"

Status file_validation(char *f_name,F_name_node **f_head)
{
    /*
    ============================================================================
    Function    : file_validation
    Description : Validates a command-line file argument and appends it to
                the f_head linked list if it is valid, non-empty, and unique.

    Logic :
    1. Finds the last '.' using strrchr(); rejects NULL, bare ".txt" names
    (extn == f_name), or any extension other than ".txt".
    2. Opens the file in read mode; if absent or unreadable, prints a warning
    and returns FAILURE.
    3. Seeks to the end of the file and checks ftell(fptr) == 0 to skip empty
    files, then closes the stream.
    4. Allocates a new F_name_node and checks existing nodes in *f_head using
    strcasecmp() to reject duplicate file names (freeing new on duplicate).
    5. Appends the new node to the end of the *f_head list and returns SUCCESS.

    Benefit : Filters out invalid, missing, empty, and duplicate input files
            up front so database creation processes only clean inputs.

    Parameters :
    f_name - File name string from command-line arguments.
    f_head - Double pointer to the head of the validated file name list.

    Return : Status
    SUCCESS - File passed all checks and was added to the file list.
    FAILURE - File failed validation, was empty, was a duplicate, or malloc failed.
    ============================================================================
    */
    char *extn = strrchr(f_name,'.');
    if(extn == NULL || extn == f_name ||(strcmp(extn,".txt")!=0))
    {
        display_warning("Not have valid extension or file name, this file is skiped",f_name);
        return FAILURE;
    }

    FILE *fptr= fopen(f_name,"r");
    if(fptr==NULL)
    {
        display_warning("This file may not present in PWD, this file is skiped",f_name);
        return FAILURE;
    }
    fseek(fptr,0,SEEK_END);
    if(ftell(fptr)==0)
    {
        display_warning("This file is empty, this file is skiped",f_name);
        return FAILURE;
    }
    fclose(fptr);
    F_name_node *new=malloc(sizeof(F_name_node));
    if(new == NULL)
    {
        display_warning("This file name could'nt save, dynamic memory allocation failed",f_name);
        return FAILURE;
    }
    new->f_name=f_name;
    new->link=NULL;
    if(*f_head==NULL)
    {
        *f_head=new;
        return SUCCESS;
    }

    while((*f_head)->link)
    {
        if(strcasecmp(f_name,(*f_head)->f_name)==0)
        {
            display_warning("This file is already exists, this file is skiped",f_name);
            free(new);
            return FAILURE;
        }
        f_head=&((*f_head)->link);
    }
    if(strcasecmp(f_name,(*f_head)->f_name)==0)
    {
        display_warning("This file is already exists, this file is skiped",f_name);
        free(new);
        return FAILURE;
    }
    (*f_head)->link=new;
    return SUCCESS;
}

Status update_database(Database_info *database_info)
{
    /*
    ============================================================================
    Function    : update_database
    Description : Restores an inverted index from a saved backup .txt file,
                validating every record and deduplicating pending CLI files.

    Logic :
    1. Prompts for a backup file name using fgets(), handling EOF, newline
    stripping, and oversized input safely.
    2. Validates the ".txt" extension, file existence, and non-zero file size,
    then rewinds the stream to the start.
    3. Reads records line by line:
    - Skips blank lines ('\n', '\r') and verifies the leading '#'.
    - Parses index (0-26), word (max 255 chars), and file_count (>= 1)
        using bounded fscanf("%d %255s %d", ...).
    - Appends the restored M_node to the end of hash_t[index].link.
    - Reads file_count Sub Nodes using bounded fscanf(" %255s %d", ...)
        with word_count >= 1, interning each file name via store_filename().
    - Verifies the closing '#' and line terminator ('\r', '\n', or EOF).
    4. Closes the file and rejects backups with zero valid entries loaded.
    5. Iterates over restored_f_head and removes each restored file name from
    f_head via remove_file_from_list() so Create will not re-index them.
    6. Displays a progress bar and returns SUCCESS.

    Benefit : Safely reconstructs the hash table from disk with strict format
            validation, heap-overflow protection, and deferred f_head
            updates so failed backups leave the pending file list intact.

    Parameters :
    database_info - Pointer to Database_info holding hash_t, f_head, and
                    restored_f_head.

    Return : Status
    SUCCESS - Backup file was fully validated and restored into hash_t.
    FAILURE - Input error, invalid/empty/corrupted backup file encountered.
    ============================================================================
    */
    int ch;
    char file_name[WORD_SIZE];
    
    printf("Enter the file name for updating database : ");
    if (fgets(file_name, WORD_SIZE, stdin) == NULL)
        return FAILURE;

    char *nl = strchr(file_name, '\n');
    if (nl != NULL)
        *nl = '\0';
    else if (!feof(stdin))
    {
        printf("\nINVALID :- Input may be too long !!\n\n");
        while ((ch = getchar()) != '\n' && ch != EOF);
        return FAILURE;
    }

    char *extn = strrchr(file_name,'.');
    if(extn == NULL ||extn == file_name|| (strcmp(extn,".txt")!=0))
    {
        display_error("Not have valid extension or file name",file_name);
        return FAILURE;
    }

    FILE *fptr= fopen(file_name,"r");
    if(fptr==NULL)
    {
        display_error("This file may not present in the current pwd",file_name);
        return FAILURE;
    }
    fseek(fptr,0,SEEK_END);
    if(ftell(fptr)==0)
    {
        display_warning("This file is empty, this file is skiped",file_name);
        fclose(fptr);
        return FAILURE;
    }
    rewind(fptr);

    int entries_loaded = 0;
    char temp_fname[WORD_SIZE];
    M_node *m_node;
    while((ch = fgetc(fptr)) != EOF)
    {
        if (ch == '\n' || ch == '\r')
            continue;
        if(ch != '#')
        {
            display_error("This file may not contain the database data in required format",file_name);
            fclose(fptr);
            return FAILURE;
        }
        m_node=restore_main_node();
        if (fscanf(fptr, "%d %255s %d", &(database_info->index), m_node->word, &(m_node->file_count)) != 3 || database_info->index < 0 || database_info->index >= 27 || m_node->file_count < 1)
        {
            free(m_node);
            display_error("This file may not contain the database data in required format", file_name);
            fclose(fptr);
            return FAILURE;
        }
        if(database_info->hash_t[database_info->index].link == NULL)
            database_info->hash_t[database_info->index].link=m_node;
        else
        {
            M_node *m_temp = database_info->hash_t[database_info->index].link;
            while (m_temp->mlink != NULL)
                m_temp = m_temp->mlink;
            m_temp->mlink = m_node;
        }
        S_node *s_prev = NULL;
        for(int i=0;i<m_node->file_count;i++)
        {
            S_node *s_node = restore_sub_node(); // allocates S_node AND s_node->f_name, sets link = NULL
            if((fscanf(fptr," %255s %d",temp_fname, &s_node->word_count) != 2) || s_node->word_count < 1)
            {
                free(s_node);
                display_error("This file may not contain the database data in required format", file_name);
                fclose(fptr);
                return FAILURE;
            }
            database_info->f_name=temp_fname;
            s_node->f_name=store_filename(database_info);

            if (m_node->slink == NULL)
                m_node->slink = s_node;
            else
                s_prev->link = s_node;
            s_prev = s_node;
        }
        ch = fgetc(fptr);
        if (ch != '#')
        {
            display_error("This file may not contain the database data in required format", file_name);
            fclose(fptr);
            return FAILURE;
        }

        ch = fgetc(fptr);
        if (ch == '\r')
            ch = fgetc(fptr);
        if (ch != '\n' && ch != EOF)
        {
            display_error("This file may not contain the database data in required format", file_name);
            fclose(fptr);
            return FAILURE;
        }
        entries_loaded++;
    }
    fclose(fptr);
    if(entries_loaded==0)
    {
        display_error("This file not containing any database data in required format", file_name);
        return FAILURE;
    }
    F_name_node *r_temp = database_info->restored_f_head;
    while (r_temp)
    {
        database_info->f_name = r_temp->f_name;
        remove_file_from_list(database_info);
        r_temp = r_temp->link;
    }
    database_info->f_name = NULL;
    for(int i=0;i<=100;i++)
    {
        printf("Updating database........%d%%\r",i);
        usleep(10000);
        fflush(stdout);
    }
    printf("\n\nDatabase successfully updated \n");
    return SUCCESS;
}

char *store_filename(Database_info *database_info)
{
    /*
    ============================================================================
    Function    : store_filename
    Description : Interns a restored backup file name in restored_f_head,
                returning an existing heap pointer if already stored or
                allocating a single shared copy if new.

    Logic :
    1. Traverses database_info->restored_f_head comparing each node's f_name
    against database_info->f_name using strcmp().
    2. If found, immediately returns the existing temp->f_name pointer.
    3. If not found, allocates an F_name_node and an exact-sized string buffer
    (strlen + 1), copies database_info->f_name into it, inserts the node
    at the head of restored_f_head, and returns the new string pointer.

    Benefit : Eliminates redundant per-Sub-Node file name allocations during
            backup restoration and centralizes heap ownership for cleanup.

    Parameters :
    database_info - Pointer to Database_info holding restored_f_head and the
                    temporary f_name string to intern.

    Return : char *
    Pointer to the unique heap-allocated file name string in restored_f_head.
    ============================================================================
    */
    F_name_node *temp = database_info->restored_f_head;
    while (temp)
    {
        if (strcmp(temp->f_name, database_info->f_name) == 0)
            return temp->f_name; // Already exists: reuse address
        temp = temp->link;
    }
    F_name_node *new_node = malloc(sizeof(F_name_node));
    if (!new_node)
    {
        display_comerror("Dynamic memory allocation failed");
        exit(FAILURE);
    }

    new_node->f_name = malloc(strlen(database_info->f_name) + 1);
    if (!new_node->f_name)
    {
        free(new_node);
        display_comerror("Dynamic memory allocation failed");
        exit(FAILURE);
    }
    strcpy(new_node->f_name, database_info->f_name);
    new_node->link = database_info->restored_f_head;
    database_info->restored_f_head = new_node;
    return new_node->f_name;
}

void cleanup_restored_files(Database_info *database_info)
{
    /*
    ============================================================================
    Function    : cleanup_restored_files
    Description : Frees all interned file name strings and list nodes stored
                in database_info->restored_f_head.

    Logic :
    1. Traverses database_info->restored_f_head starting at curr.
    2. Saves curr->link, frees curr->f_name, frees curr, and advances.
    3. Resets database_info->restored_f_head = NULL.

    Benefit : Releases all backup file name memory cleanly when an update
            fails and rolls back, preventing heap leaks.

    Parameters :
    database_info - Pointer to Database_info holding restored_f_head.

    Return : void
    ============================================================================
    */
    if(database_info->restored_f_head==NULL)
        return;
    F_name_node *curr = database_info->restored_f_head;
    while (curr)
    {
        F_name_node *next = curr->link;
        free(curr->f_name);
        free(curr);
        curr = next;
    }
    database_info->restored_f_head = NULL;
}

M_node *restore_main_node(void)
{
    /*
    ============================================================================
    Function    : restore_main_node
    Description : Allocates and zero-initializes an empty Main Node for
                populating from a backup file record.

    Logic :
    1. Allocates M_node via malloc(); terminates with an error on failure.
    2. Initializes file_count = 0, word[0] = '\0', mlink = NULL, and
    slink = NULL.
    3. Returns the allocated M_node pointer.

    Benefit : Ensures restored Main Nodes begin with safe NULL pointers so
            partial rollback via cleanup_database() never dereferences
            uninitialized links.

    Parameters :
    void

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
    m_new->file_count=0;
    m_new->word[0]='\0';
    m_new->mlink=NULL;
    m_new->slink=NULL;
    return m_new;
}

S_node *restore_sub_node(void)
{
    /*
    ============================================================================
    Function    : restore_sub_node
    Description : Allocates and initializes an empty Sub Node for populating
                from a backup file record.

    Logic :
    1. Allocates S_node via malloc(); terminates with an error on failure.
    2. Initializes f_name = NULL, word_count = 0, and link = NULL.
    3. Returns the allocated S_node pointer.

    Benefit : Prepares a clean Sub Node whose f_name is later bound to an
            interned string from store_filename() without extra allocation.

    Parameters :
    void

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
    s_new->f_name = NULL;
    s_new->word_count=0;
    s_new->link=NULL;
    return s_new;
}

Status remove_file_from_list(Database_info *database_info)
{
    /*
    ============================================================================
    Function    : remove_file_from_list
    Description : Removes a matching file name node from database_info->f_head
                if present, freeing the removed F_name_node.

    Logic :
    1. Returns FAILURE immediately if database_info->f_head is NULL.
    2. Checks if the head node's f_name matches database_info->f_name via
    strcmp(); if so, advances f_head, frees the old head, and returns
    SUCCESS.
    3. Otherwise traverses the remaining list tracking previous and current
    nodes; when matched, unlinks and frees the node and returns SUCCESS.
    4. Returns SUCCESS if the file name was not present in f_head.

    Benefit : Prevents files already restored from a backup from being
            re-indexed if the user subsequently runs Create Database.

    Parameters :
    database_info - Pointer to Database_info holding f_head and target f_name.

    Return : Status
    SUCCESS - Node was removed or was not present in f_head.
    FAILURE - f_head list was already empty.
    ============================================================================
    */
    F_name_node *f_name_temp=database_info->f_head;
    F_name_node *f_name_pre=database_info->f_head;
    if(f_name_temp==NULL)
        return FAILURE;
    if(strcmp(f_name_temp->f_name,database_info->f_name)==0)
    {
        database_info->f_head=f_name_temp->link;
        free(f_name_temp);  
        return SUCCESS;
    }
    f_name_temp=f_name_temp->link;
    while(f_name_temp)
    {
        if(strcmp(f_name_temp->f_name,database_info->f_name)==0)
        {
            f_name_pre->link=f_name_temp->link;
            free(f_name_temp);
            return SUCCESS;
        }
        f_name_pre=f_name_temp;
        f_name_temp=f_name_temp->link;
    }
    return SUCCESS;
}

Status save_database(Database_info *database_info)
{
    /*
    ============================================================================
    Function    : save_database
    Description : Prompts the user for an output .txt file name and writes
                the entire hash table to disk in backup format.

    Logic :
    1. Reads the target file name with fgets(), rejecting oversized inputs
    and stripping the trailing newline.
    2. Validates that the file name has a ".txt" extension and is not a bare
    ".txt" name.
    3. Opens the file in write mode ("w"); reports an error and returns
    FAILURE if opening fails.
    4. Iterates across all 27 hash buckets and calls save_mnode() for every
    Main Node in each populated bucket.
    5. Closes the file stream, displays a progress bar, and returns SUCCESS.

    Benefit : Persists the in-memory inverted index to a portable backup file
            that can be restored in later sessions via Update Database.

    Parameters :
    database_info - Pointer to Database_info containing hash_t.

    Return : Status
    SUCCESS - Database was successfully serialized and saved to disk.
    FAILURE - Invalid input, invalid extension, or file open failure.
    ============================================================================
    */
    int ch;
    char file_name[WORD_SIZE]={0};
    
    printf("Enter the file name for saving database : ");
    if(fgets(file_name,WORD_SIZE,stdin) != NULL)
    {
        if (strchr(file_name, '\n') == NULL)
        {
            printf("\nINVALID :- Input may be too long !!\n\n");
            while ((ch = getchar()) != '\n' && ch != EOF);
            return FAILURE;
        }
        *(strchr(file_name, '\n'))='\0';
    }

    char *extn = strrchr(file_name,'.');
    if(extn == NULL || extn == file_name || (strcmp(extn,".txt")!=0))
    {
        display_error("Not have valid extension or file name",file_name);
        return FAILURE;
    }

    FILE *fptr= fopen(file_name,"w");
    if(fptr==NULL)
    {
        display_error("This file permission denied",file_name);
        return FAILURE;
    }

    for(int i=0;i<27;i++)
    {
        if(database_info->hash_t[i].link!=NULL)
        {
            M_node *m_node=database_info->hash_t[i].link;
            while(m_node)
            {
                save_mnode(m_node,i,fptr);
                m_node=m_node->mlink;
            }
        }
    }
    fclose(fptr);
    for(int i=0;i<=100;i++)
    {
        printf("Saving database........%d%%\r",i);
        usleep(10000);
        fflush(stdout);
    }
    printf("\n\ndatabase successfully saved !!\n");
    return SUCCESS;
}

void save_mnode(M_node *m_node,int index,FILE *fptr)
{
    /*
    ============================================================================
    Function    : save_mnode
    Description : Serializes a single Main Node and all of its chained Sub
                Nodes as one formatted backup record line.

    Logic :
    1. Writes "#<index> <word> <file_count>" to fptr.
    2. Traverses m_node->slink, appending " <f_name> <word_count>" for each
    Sub Node.
    3. Appends "#\n" to terminate the record.

    Benefit : Produces a clean, unambiguous space-delimited record format
            compatible with update_database() even for words containing
            punctuation characters.

    Parameters :
    m_node - Pointer to the Main Node to serialize.
    index  - Hash bucket index (0-26) of the Main Node.
    fptr   - Open FILE stream for the destination backup file.

    Return : void
    ============================================================================
    */
    fprintf(fptr,"#%d %s %d",index,m_node->word,m_node->file_count);
    S_node *s_node=m_node->slink;
    while(s_node)
    {
        fprintf(fptr," %s %d",s_node->f_name,s_node->word_count);
        s_node=s_node->link;
    }
    fprintf(fptr,"#\n");
}

void cleanup_all(Database_info *database_info)
{
    if (database_info == NULL)
        return;

    cleanup_database(database_info);
    cleanup_restored_files(database_info);
    F_name_node *curr = database_info->f_head;
    while (curr)
    {
        F_name_node *next = curr->link;
        free(curr); 
        curr = next;
    }
    database_info->f_head = NULL;
}

void display_warning(char *warn,char *f_name)
{
    printf("%-9s : %s - %s !!\n","[WARNING]",f_name,warn);
}

void display_error(char *err,char *f_name)
{
    printf("%-9s : %s - %s !!\n","[ERROR]",f_name,err);
}

void display_comerror(char *error)
{
    printf("\n%-9s : %s !!\n","[ERROR]",error);
    //display_help();
    printf("\n************** Programm Terminated **************\n\n");
}