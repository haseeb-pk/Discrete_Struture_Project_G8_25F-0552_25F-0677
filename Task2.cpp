
#include <iostream>
using namespace std;

const int MAX = 10;

int arr[MAX][MAX];
char name[MAX];
int n = 7;
int color[MAX];

void addEdge(int x, int y)
{
    arr[x][y] = 1;
    arr[y][x] = 1;
}

void displayMatrix()
{
    cout << "\n....";
    for(int i=0; i<n; i++)
        cout << name[i] << " ";

    cout << endl;

    for(int i=0; i<n; i++)
    {
        cout << name[i] << " : ";
        for(int j=0; j<n; j++)
            cout << arr[i][j] << " ";

        cout << endl;
    }
}
bool bipartite()
{
    for(int i=0; i<n; i++)
        color[i] = -1;

    int q[MAX];
    int front, rear;

    for(int i=0; i<n; i++)
    {
        if(color[i] == -1)
        {
            front = rear = 0;
            q[rear++] = i;
            color[i] = 0;

            while(front < rear)
            {
                int x = q[front++];

                for(int y=0; y<n; y++)
                {
                    if(arr[x][y] == 1)
                    {
                        if(color[y] == -1)
                        {
                            color[y] = 1-color[x];
                            q[rear++] = y;
                        }
                        else if(color[y] == color[x])
                        {
                            cout << "Conflict edge: "
                                 << name[x] << "...."
                                 << name[y] << endl;
                            return false;
                        }
                    }
                }
            }
        }
    }

    return true;
}
void displaySets()
{
    cout << "Set 1....";
    for(int i=0; i<n; i++)
        if(color[i] == 0)
            cout << name[i] << " "<<endl;

    cout << "Set 2: ";
    for(int i=0; i<n; i++)
        if(color[i] == 1)
            cout << name[i] << " "<<endl;
    cout << endl;
}

void makeBipartite()
{
    int E = 4;
    int G = 6;
    int M = 7;

    name[M] = 'M';

    arr[E][G] = 0;
    arr[G][E] = 0;

    addEdge(E,M);
    addEdge(M,G);

    n++;

    cout << "E to G Edge is breaked and added using E to M then M to G....."<<endl;
}

int main()
{
    for(int i=0; i<7; i++)
        name[i] = 'A'+i;

    addEdge(0,1);
    addEdge(0,2);
    addEdge(1,3);
    addEdge(2,3);
    addEdge(3,4);
    addEdge(4,5);
    addEdge(5,6);
    addEdge(4,6);

    int choice;
    do
    {
        cout << "***** Question 2.....Make Graphs and check *****"<<endl;
        cout << "1.Bipartite verify and Make it Bipartite(if not)"<<endl;
        cout << " 2. Display Matrix"<<endl;
        cout << " 3. End"<<endl;
        cout << "Please Enter yourchoice..... ";
        cin >> choice;

        if(choice == 1)
        {
            displayMatrix();

            if(bipartite())
            {
                cout << "Yes...Bipartite"<<endl;
                displaySets();
            }
            else
            {
                cout << " not bipartite...."<<endl;

                makeBipartite();
                if(bipartite())
                {
                    cout << "Graph is now Bipartite\n";
                    displaySets();
                }
            }
        }
        else if(choice == 2)
        {
            displayMatrix();
        }

    }while(choice != 3);

    return 0;
}
