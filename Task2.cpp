
#include <iostream>
using namespace std;

const int MAX = 10;
int traverse[MAX];
int path[MAX];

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
    cout << "Group 1: ";
    for(int i=0; i<n; i++)
        if(color[i] == 0)
            cout << name[i] << " "<<endl;

    cout << "Group 2: ";
    for(int i=0; i<n; i++)
        if(color[i] == 1)
            cout << name[i] << " "<<endl;
    cout << endl;
}


bool hamaltonian(int pos)
{
    if(pos == n)
        return true;

    int u = path[pos-1];

    for(int v=0; v<n; v++)
    {
        if(arr[u][v] == 1 && !traverse[v])
        {
            traverse[v] = 1;
            path[pos] = v;

            if(hamaltonian(pos+1))
                return true;

            traverse[v] = 0;
        }
    }

    return false;
}

bool findPath()
{
    for(int start=0; start<n; start++)
    {
        for(int i=0; i<n; i++)
            traverse[i] = 0;

        path[0] = start;
        traverse[start] = 1;

        if(hamaltonian(1))
            return true;
    }

    return false;
}

bool hamCircuit(int pos)
{
    if(pos == n)
        return arr[path[n-1]][path[0]] == 1;

    int u = path[pos-1];

    for(int v=0; v<n; v++)
    {
        if(arr[u][v] == 1 && !traverse[v])
        {
            traverse[v] = 1;
            path[pos] = v;

            if(hamCircuit(pos+1))
                return true;

            traverse[v] = 0;
        }
    }

    return false;
}

bool findCircuit()
{
    for(int start=0; start<n; start++)
    {
        for(int i=0; i<n; i++)
            traverse[i] = 0;

        path[0] = start;
        traverse[start] = 1;

        if(hamCircuit(1))
            return true;
    }

    return false;
}

void printPath(bool circuit)
{
    cout << "....";
    for(int i=0; i<n; i++)
        cout << name[path[i]] << "->";

    if(circuit)
        cout << name[path[0]];

    cout << "...." << endl;
}

void makeHamiltonian()
{
    addEdge(5,2);
    cout << "Edges from F to C are added...."<<endl;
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
        cout << "2. Hamiltonian Path and Circuit\n";
        cout << " 3. Display Matrix"<<endl;
        cout << " 4. End"<<endl;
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
                    cout << "yes Graph is Bipartite Now"<<endl;
                    displaySets();
                }
            }
        }
        else if(choice == 3)
        {
            displayMatrix();
        }
        else if(choice == 2)
{
    if(findPath())
    {
        cout << "Hamiltonian Path: ";
        printPath(false);
    }
    else
        cout << " Not Hamiltonian Path\n";

    if(findCircuit())
    {
        cout << "Hamiltonian Circuit..... ";
        printPath(true);
    }
    else
    {
        cout << "Not Hamiltonian Circuit\n";

        makeHamiltonian();

        if(findCircuit())
        {
            cout << "Circuit after modification: ";
            printPath(true);
        }

        cout << "Cheking Bipartite..... "<< (bipartite() ? "Yes" : "No") << endl;
    }
}
    }while(choice != 4);

    return 0;
}
