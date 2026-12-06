
#include <iostream>
using namespace std;

const int MAX = 10;
int traverse[MAX];
int path[MAX];

int arr[MAX][MAX];
char name[MAX];
int n = 7;
int color[MAX];

struct Edge
{
    int u, v, w;
};

Edge edges[30];
int ec = 0;
int parent[MAX];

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


void buildEdges()
{
    ec = 0;

    for(int i=0; i<n; i++)
    {
        for(int j=i+1; j<n; j++)
        {
            if(arr[i][j] == 1)
            {
                int w = 0;

                if(i==0 && j==1) w=4;
                if(i==0 && j==2) w=6;
                if(i==1 && j==3) w=5;
                if(i==2 && j==3) w=3;
                if(i==3 && j==4) w=8;
                if(i==4 && j==5) w=2;
                if(i==5 && j==6) w=7;
                if(i==4 && j==7) w=3;
                if(i==6 && j==7) w=4;
                if(i==2 && j==5) w=9;

                edges[ec].u = i;
                edges[ec].v = j;
                edges[ec].w = w;

                ec++;
            }
        }
    }
}

// Sort edges by weight
void sortEdges()
{
    for(int i=0; i<ec-1; i++)
    {
        for(int j=0; j<ec-i-1; j++)
        {
            if(edges[j].w > edges[j+1].w)
            {
                Edge temp = edges[j];
                edges[j] = edges[j+1];
                edges[j+1] = temp;
            }
        }
    }
}

// Find parent
int find(int x)
{
    if(parent[x] == x)
        return x;

    parent[x] = find(parent[x]);
    return parent[x];
}

// Join sets
void unite(int a, int b)
{
    int x = find(a);
    int y = find(b);

    parent[x] = y;
}

// Kruskal mst
void kruskal()
{
    buildEdges();
    sortEdges();

    for(int i=0; i<n; i++)
        parent[i] = i;

    int total = 0;
    int count = 0;

    cout << "\n***** Kruskal mst *****\n";
    cout << "Edges considered\n";

    for(int i=0; i<ec; i++)
    {
        int u = edges[i].u;
        int v = edges[i].v;
        int w = edges[i].w;

        if(find(u) != find(v))
        {
            unite(u,v);

            cout << name[u] << "to " << name[v]
                 << " ..... " << w << "..... Valid"<<endl;

            total += w;
            count++;
        }
        else
        {
            cout << name[u] << " to " << name[v]
                 << " ...." << w << ".... InValid"<<endl;
        }

        if(count == n-1)
            break;
    }

    if(count == n-1)
        cout << "\nMst total weight = " << total << endl;
    else
        cout << "No spanning tree exists"<<endl;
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
    cout << "1. Bipartite verify and make it Bipartite"<<endl;
    cout << "2. Hamiltonian Path and Circuit"<<endl;
    cout << "3. Kruskal mst"<<endl;
    cout << "4. Display Matrix"<<endl;
    cout << "5. End"<<endl;
    cout << "Please Enter your choice..... ";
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
    kruskal();
}
else if(choice == 4)
{
    displayMatrix();
}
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
    }while(choice != 5);

    return 0;
}
