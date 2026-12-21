#include "database.h"

Status file_validation(char *f_name,F_name_node **f_head)
{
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
    fprintf(fptr,"#%d %s %d",index,m_node->word,m_node->file_count);
    S_node *s_node=m_node->slink;
    while(s_node)
    {
        fprintf(fptr," %s %d",s_node->f_name,s_node->word_count);
        s_node=s_node->link;
    }
    fprintf(fptr,"#\n");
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