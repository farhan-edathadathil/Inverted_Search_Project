#include"database.h"

void hash_initialise(Hash_t *hash_t)
{
    for(int i=0;i<27;i++)
    {
        hash_t[i].index=i;
        hash_t[i].link=NULL;
    }
}

Status select_operation(Database_info *database_info)
{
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
            exit(FAILURE);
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
                    exit(SUCCESS);
                }
                again:
                printf("\nYou are going to exit -> do you want to save the changes before exit?\n");
                printf("\nEnter (YES -Y or NO -N) : ");
                ret = scanf(" %c", &save);
                if (ret == EOF)
                {
                    printf("\nEOF detected. Exiting without saving !!\n");
                    exit(SUCCESS);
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
                        exit(SUCCESS);
                    goto again;
                }
                else if (save == 'N' || save == 'n')
                {
                    printf("\nExit without saving changes !!\n");
                    exit(SUCCESS);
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