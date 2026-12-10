#include "database.h"

Status file_validation(char *f_name,F_name_node **f_head)
{
    char *extn = strrchr(f_name,'.');
    if(extn == NULL || (strcasecmp(extn,".txt")!=0))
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

void display_warning(char *warn,char *f_name)
{
    printf("%-9s : %s - %s !!\n","[WARNING]",f_name,warn);
}

void display_comerror(char *error)
{
    printf("\n%-9s : %s !!\n","[ERROR]",error);
    //display_help();
    printf("\n************** Programm Terminated **************\n\n");
}