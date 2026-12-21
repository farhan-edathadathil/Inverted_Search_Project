#include"database.h"

int main(int argc,char **argv)
{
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
    return SUCCESS;
}