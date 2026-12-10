#include"database.h"

int main(int argc,char **argv)
{
    if(argc<2)
    {
        display_comerror("Not enough argument");
        return FAILURE;
    }

    heads allhead={NULL};

    for(int i=1;i<argc;i++)
    {
        file_validation(argv[i],&(allhead.f_head));
    }

    if(allhead.f_head == NULL)
    {
        display_comerror("All file name arguments are invalid");
        return FAILURE;
    }
    F_name_node *temp=allhead.f_head;
    while(temp)
    {
        printf("%s ",temp->f_name);
        temp=temp->link;
    }
    printf("- these files are valid\n");
}