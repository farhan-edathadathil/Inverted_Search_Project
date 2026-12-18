#include "database.h"

Status file_validation(char *f_name,F_name_node **f_head)
{
    char *extn = strrchr(f_name,'.');
    if(extn == NULL || (strcmp(extn,".txt")!=0))
    {
        display_warning("Not have valid extension, this file is skiped",f_name);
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
        return FAILURE;
    }
    (*f_head)->link=new;
    return SUCCESS;
}

Status restore_database(Database_info *database_info)
{
    return SUCCESS;
}

Status save_database(Database_info *database_info)
{
    char ch;
    char file_name[WORD_SIZE];
    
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
    if(extn == NULL || (strcmp(extn,".txt")!=0))
    {
        display_error("Not have valid extension",file_name);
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
    printf("\nDtabase saved successfully !!\n");
    return SUCCESS;
}

void save_mnode(M_node *m_node,int index,FILE *fptr)
{
    fprintf(fptr,"#%d;%s;%d",index,m_node->word,m_node->file_count);
    S_node *s_node=m_node->slink;
    while(s_node)
    {
        fprintf(fptr,";%s;%d",s_node->f_name,s_node->word_count);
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