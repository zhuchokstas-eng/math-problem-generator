#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <map>
#include <functional>
#include <fstream>
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <utility>
using namespace std;

// ============================================================
//  Базовый класс задачи.
//  Каждый тип задач — наследник Task и хранит всю информацию
//  о себе: условие, ответ и заголовок раздела.
//  Генерация (с вызовами rand()) выполняется в конструкторе наследника.
// ============================================================
class Task {
public:
    string quest;                       // условие (LaTeX)
    string answ;                        // ответ (LaTeX)
    virtual string title() const = 0;   // заголовок раздела с условиями
    virtual ~Task() = default;
};

// ============================================================
//  Общие настройки, задаваемые из командной строки (--difficulty=,
//  --stories=), применяются всеми типами задач при генерации.
//  --stories= указывается ОТДЕЛЬНО для каждого типа задач
//  (--stories=motion:0,2;work:1), потому что номера сюжетов у разных
//  типов означают разное (0 у motion — "катер", 0 у work — "мастера");
//  g_current_type выставляется перед генерацией очередной группы задач
//  одного типа, чтобы pick_story() знал, чей список сюжетов смотреть.
// ============================================================
static int g_difficulty = 1;      // 0 = лёгкий, 1 = средний (по умолчанию), 2 = сложный
static map<string, vector<int>> g_stories_by_type;  // тип -> разрешённые индексы сюжетов
static string g_current_type;                       // тип, который генерируется прямо сейчас

// масштабирует диапазон случайных чисел (base — "ширина" диапазона,
// как исторически используемый maxrandom) под текущую сложность
int scale_range(int base)
{
    if(g_difficulty==0) return max(4, base*2/3);
    if(g_difficulty==2) return base*3/2;
    return base;
}

// выбирает индекс сюжета 0..total-1 с учётом ограничения --stories=
// для текущего генерируемого типа (g_current_type)
int pick_story(int total)
{
    auto it=g_stories_by_type.find(g_current_type);
    if(it==g_stories_by_type.end() || it->second.empty())
        return rand()%total;
    return it->second[rand()%it->second.size()];
}

// имена и виды транспорта для текстовых задач — только именительный
// падеж, чтобы не склонять имена собственные (избегаем грамматических
// ошибок); фразы вида "скорость, с которой ехал X" держат имя в
// именительном падеже как подлежащее собственного предложения.
static const vector<string> PERSON_NAMES = {
    "Антон","Борис","Вадим","Гриша","Денис","Егор","Женя","Игорь",
    "Кирилл","Макс","Никита","Олег","Паша","Рома","Серёжа","Тима"
};
static const vector<string> VEHICLE_PHRASES = {
    "на велосипеде","на мотоцикле","на электросамокате","на роликах","на лыжах"
};

string random_name()
{
    return PERSON_NAMES[rand()%PERSON_NAMES.size()];
}

// возвращает два разных случайных имени
pair<string,string> two_random_names()
{
    string n1=random_name(), n2;
    do { n2=random_name(); } while(n2==n1);
    return {n1,n2};
}

string random_vehicle_phrase()
{
    return VEHICLE_PHRASES[rand()%VEHICLE_PHRASES.size()];
}

// форматирует одно слагаемое coef*var со знаком; first опускает "+" спереди
string term(int coef, const string& var, bool first)
{
    if(coef==0) return "";
    string s;
    if(coef>0)
        s = first ? "" : "+";
    else
    {
        s = "-";
        coef = -coef;
    }
    if(var.empty())
        s += to_string(coef);
    else
    {
        if(coef!=1)
            s += to_string(coef);
        s += var;
    }
    return s;
}

// ============================================================
//  Конкретная задача: упростить выражение вида sqrt(a +- c*sqrt(b))
//  (логика генерации не менялась, последовательность rand() та же)
// ============================================================
class ubratcoren : public Task {
public:
    int maxrandom = scale_range(10);
    int a;
    int b;
    int an1;
    int an2;
    int ank1;
    int ank2;
    int qu1;
    int qu2;
    int qu3;
    char znak;

    string title() const override { return "Упростите выражение:"; }

    ubratcoren()
    {
        a=(rand()%maxrandom)+1;
        b=(rand()%a)+1;
        if(rand()%2==0)
            znak='+';
        else
            znak='-';
        while (sqrt(a*b)==llround(sqrt(a*b)))
        {
            a=(rand()%maxrandom)+1;
            b=(rand()%a)+1;
        }
        //задача
        qu1=(a+b);
        qu2=2;
        qu3=a*b;
        if(rand()%2==0)
        {
            for(int i=maxrandom;i>0;i--)
            {
                if((qu3%(i*i)==0))
                {
                    qu2=qu2*i;
                    qu3=qu3/(i*i);
                }
            }
        }
        else
        {
            qu3=qu2*qu2*qu3;
            qu2=1;
        }
        if(qu2==1)
            quest="$\\sqrt{"+to_string(qu1)+znak+"\\sqrt{"+to_string(qu3)+"}}$";
        else
            quest="$\\sqrt{"+to_string(qu1)+znak+to_string(qu2)+"\\sqrt{"+to_string(qu3)+"}}$";
        //ответ
        an1=a;
        an2=b;
        ank1=1;
        ank2=1;
        for(int i=llround(sqrt(maxrandom));i>0;i--)
        {
            if(an1%(i*i)==0)
            {
                ank1=ank1*i;
                an1=an1/(i*i);
            }
            if(an2%(i*i)==0)
            {
                ank2=ank2*i;
                an2=an2/(i*i);
            }
        }
        if(an1==an2)
        {
            answ="$"+to_string(llround((ank1*sqrt(an1)+ank2*(an2))))+"$";
        }
        else
        {
            if(an1==1)
            {
                answ="$"+ to_string(ank1);
            }
            else if(ank1==1)
            {
                answ="$\\sqrt{"+ to_string(an1)+"}";
            }
            else
            {
                answ="$"+ to_string(ank1)+"\\sqrt{"+to_string(an1)+"}";
            }
            answ=answ+znak;
            if(an2==1)
            {
                answ=answ+to_string(ank2)+"$";
            }
            else if(ank2==1)
            {
                answ=answ+"\\sqrt{"+ to_string(an2)+"}$";
            }
            else
            {
                answ=answ+to_string(ank2)+"\\sqrt{"+to_string(an2)+"}$";
            }
        }
    }
};
// ============================================================
//  Конкретная задача: линейное уравнение ax+b=c с целым корнем
//  (строится от готового x, а не наоборот).
// ============================================================
class linearequ : public Task {
public:
    int maxrandom = scale_range(20);
    int a;
    int b;
    int c;
    int x;

    string title() const override { return "Решите уравнение:"; }

    linearequ()
    {
        x=(rand()%maxrandom)-maxrandom/2;
        do
        {
            a=(rand()%maxrandom)-maxrandom/2;
        } while(a==0);
        b=(rand()%maxrandom)-maxrandom/2;
        c=a*x+b;

        quest="$"+term(a,"x",true)+term(b,"",false)+"="+to_string(c)+"$";
        answ="$x="+to_string(x)+"$";
    }
};

// ============================================================
//  Конкретная задача: квадратное уравнение ax^2+bx+c=0 с целыми
//  корнями (уравнение строится от корней x1,x2, а не наоборот,
//  чтобы ответ гарантированно был целым).
// ============================================================
class quadraticequ : public Task {
public:
    int maxrandom = scale_range(20);
    int a;
    int b;
    int c;
    int x1;
    int x2;

    string title() const override { return "Решите уравнение:"; }

    quadraticequ()
    {
        x1=(rand()%maxrandom)-maxrandom/2;
        x2=(rand()%maxrandom)-maxrandom/2;
        do
        {
            a=(rand()%maxrandom)-maxrandom/2;
        } while(a==0);
        b=-a*(x1+x2);
        c=a*x1*x2;

        quest="$"+term(a,"x^2",true)+term(b,"x",false)+term(c,"",false)+"=0$";

        if(x1==x2)
            answ="$x="+to_string(x1)+"$";
        else
        {
            int lo=min(x1,x2), hi=max(x1,x2);
            answ="$x_1="+to_string(lo)+",\\ x_2="+to_string(hi)+"$";
        }
    }
};

// ============================================================
//  Текстовая задача на движение, сводящаяся к квадратному уравнению
//  относительно искомой скорости v. Один тип задач — четыре сюжета,
//  случайно выбираемые при каждой генерации, чтобы вариант не
//  состоял из однотипных формулировок. Внутри каждого сюжета —
//  случайные имена/вид транспорта и случайно выбранная искомая
//  величина (скорость или время), чтобы задачи не повторялись
//  буквально:
//   0) катер по реке: D/(v+c)+D/(v-c)=T, т.е. T*v^2-2D*v-T*c^2=0.
//      Числа от готового v: D=k*(v^2-c^2), T=2*k*v. Время по течению
//      и против течения — тоже целые (Td=k*(v-c), Tu=k*(v+c)),
//      поэтому вопрос может просить либо скорость, либо одно из
//      этих времён — всё равно нужно решать то же уравнение.
//   1,2,3) движение с изменением скорости: S/v-S/(v+a)=t, т.е.
//      t*v^2+t*a*v-S*a=0. Числа от готового v: S=k*v*(v+a), t=k*a.
//      Первоначальное время t0=S/v=k*(v+a) тоже целое, поэтому
//      вопрос может просить либо скорость, либо это время.
//      (поезд увеличил скорость / случайный персонаж на случайном
//      транспорте увеличил скорость / второй едет вдогонку —
//      один и тот же расчёт в трёх разных формулировках)
// ============================================================
class motionproblem : public Task {
public:
    int v;      // искомая скорость (или базовая величина для производных)
    int story;

    string title() const override { return "Решите задачу:"; }

    motionproblem()
    {
        v=(rand()%scale_range(15))+6;      // 6..20 (ширина диапазона масштабируется сложностью)
        story=pick_story(4);

        if(story==0)
        {
            int c=(rand()%4)+1;       // 1..4, всегда c<v
            int k=(rand()%2)+1;       // 1..2
            int D=k*(v*v-c*c);
            int T=2*k*v;
            int Td=k*(v-c);           // время по течению
            int Tu=k*(v+c);           // время против течения
            int ask=rand()%3;
            string premise="Катер прошёл "+to_string(D)+" км по течению реки и вернулся обратно в тот же "
                            "пункт, затратив на всё путешествие "+to_string(T)+" ч. Скорость течения реки "
                            "равна "+to_string(c)+" км/ч. ";
            if(ask==0)
            {
                quest=premise+"Найдите собственную скорость катера.";
                answ="$v="+to_string(v)+"$ км/ч";
            }
            else if(ask==1)
            {
                quest=premise+"Найдите время, которое катер шёл по течению.";
                answ="$t="+to_string(Td)+"$ ч";
            }
            else
            {
                quest=premise+"Найдите время, которое катер шёл против течения.";
                answ="$t="+to_string(Tu)+"$ ч";
            }
        }
        else
        {
            int a=(rand()%4)+2;       // 2..5
            int k=(rand()%2)+1;       // 1..2
            int S=k*v*(v+a);
            int t=k*a;
            int t0=k*(v+a);           // первоначальное время в пути, S/v
            int askSpeed=rand()%2;    // 0 = спросить скорость, 1 = спросить время

            if(story==1)
            {
                string premise="Поезд должен был пройти "+to_string(S)+" км с постоянной скоростью. Через "
                                "некоторое время после отправления он увеличил скорость на "+to_string(a)+
                                " км/ч и затратил на весь путь на "+to_string(t)+" ч меньше, чем предполагалось. ";
                if(askSpeed==0)
                {
                    quest=premise+"Найдите первоначальную скорость поезда.";
                    answ="$v="+to_string(v)+"$ км/ч";
                }
                else
                {
                    quest=premise+"Найдите время, за которое поезд должен был пройти путь, если бы шёл с "
                          "первоначальной скоростью всё время.";
                    answ="$t="+to_string(t0)+"$ ч";
                }
            }
            else if(story==2)
            {
                string name=random_name();
                string vehicle=random_vehicle_phrase();
                string premise=name+" должен был проехать "+vehicle+" "+to_string(S)+" км с постоянной "
                                "скоростью. Через некоторое время он увеличил скорость на "+to_string(a)+
                                " км/ч и в результате затратил на весь путь на "+to_string(t)+
                                " ч меньше, чем рассчитывал. ";
                if(askSpeed==0)
                {
                    quest=premise+"Найдите скорость, с которой "+name+" планировал двигаться первоначально.";
                    answ="$v="+to_string(v)+"$ км/ч";
                }
                else
                {
                    quest=premise+"Найдите время, которое "+name+" рассчитывал затратить на весь путь "
                          "первоначально.";
                    answ="$t="+to_string(t0)+"$ ч";
                }
            }
            else
            {
                auto names=two_random_names();
                string vehicle=random_vehicle_phrase();
                string premise="Из пункта A в пункт B выехал "+names.first+" "+vehicle+". Через "+
                                to_string(t)+" ч вслед за ним из пункта A выехал "+names.second+" "+vehicle+
                                ", скорость которого на "+to_string(a)+" км/ч больше. В пункт B они прибыли "
                                "одновременно. Расстояние AB равно "+to_string(S)+" км. ";
                if(askSpeed==0)
                {
                    quest=premise+"Найдите скорость, с которой ехал "+names.first+".";
                    answ="$v="+to_string(v)+"$ км/ч";
                }
                else
                {
                    quest=premise+"Найдите скорость, с которой ехал "+names.second+".";
                    answ="$v="+to_string(v+a)+"$ км/ч";
                }
            }
        }
    }
};

// ============================================================
//  Текстовая задача на совместную работу: один исполнитель
//  выполняет заказ на a часов быстрее другого; работая вместе,
//  они тратят t часов. Сводится к 1/v+1/(v+a)=1/t, то есть к
//  квадратному уравнению v^2+(a-2t)v-ta=0 относительно времени v
//  более быстрого исполнителя.
//  Числа подбираются так, чтобы всё было целым: берём m<n,
//  v=m*(m+n), a=n^2-m^2, t=m*n — тогда 1/v+1/(v+a)=1/t выполняется
//  точно (стандартная параметризация пифагоровых "рабочих" чисел).
//  Четыре сюжета (мастера/трубы/принтеры/принтеры для класса) на
//  одной и той же арифметике. В сюжете "мастера" — случайные имена;
//  в любом сюжете вопрос может просить время либо более быстрого
//  (v), либо более медленного (v+a) исполнителя — оба варианта
//  требуют решить то же уравнение. Важно: неизвестная здесь — время,
//  а не скорость (контрольных/мин), так как при сложении скоростей
//  (рез-тов в минуту) уравнение линейно; квадратное получается только
//  при сложении обратных величин (времён), поэтому "сколько печатает
//  второй принтер в минуту" нельзя сделать квадратной задачей без
//  искажения условия — а "за сколько минут справится принтер" можно.
// ============================================================
class workproblem : public Task {
public:
    int v;      // искомое время (быстрого или медленного исполнителя)
    int story;

    string title() const override { return "Решите задачу:"; }

    workproblem()
    {
        int span=scale_range(4);
        int m=(rand()%span)+1;             // 1..span
        int n=m+(rand()%span)+1;           // m+1..m+span, гарантирует n>m
        int fast=m*(m+n);
        int a=n*n-m*m;
        int t=m*n;
        int slow=fast+a;
        story=pick_story(4);
        bool askFast=(rand()%2==0);
        v=askFast?fast:slow;
        string unit="ч";

        if(story==0)
        {
            auto names=two_random_names();
            string premise=names.first+" может выполнить заказ на "+to_string(a)+" ч быстрее, чем "+
                           names.second+". Работая вместе, они выполняют заказ за "+to_string(t)+" ч. ";
            quest=premise+"За сколько часов может выполнить заказ "+(askFast?names.first:names.second)+
                  ", работая один?";
        }
        else if(story==1)
            quest="Первая труба может наполнить бассейн на "+to_string(a)+" ч быстрее, чем вторая. Работая "
                  "одновременно, трубы наполняют бассейн за "+to_string(t)+" ч. За сколько часов наполнит "
                  "бассейн "+(askFast?string("первая"):string("вторая"))+" труба, работая одна?";
        else if(story==2)
            quest="Один принтер может напечатать тираж на "+to_string(a)+" ч быстрее другого. Работая "
                  "одновременно, принтеры печатают тираж за "+to_string(t)+" ч. За сколько часов напечатает "
                  "тираж "+(askFast?string("более быстрый"):string("более медленный"))+" принтер, работая один?";
        else
        {
            unit="мин";
            // число контрольных — чисто сюжетная деталь; последняя цифра
            // ограничена {0,5,6,7,8,9}, чтобы всегда было верно падежное
            // окончание "N контрольных работ/копий" (родительный мн.ч.),
            // а не "21 работа"/"33 копии" (другое склонение для 1-4)
            static const int units_opts[]={0,5,6,7,8,9};
            int x=((rand()%3)+1)*10 + units_opts[rand()%6];   // 10..39, оканчивается на 0 или 5-9
            quest="Учителю нужно распечатать "+to_string(x)+" контрольных работ. Первый принтер может "
                  "распечатать все "+to_string(x)+" копий на "+to_string(a)+" мин быстрее, чем второй. "
                  "Работая одновременно, оба принтера распечатали все копии за "+to_string(t)+" мин. "
                  "За сколько минут справится с этой работой "+(askFast?string("более быстрый"):string("более медленный"))+
                  " принтер, работая один?";
        }

        answ="$v="+to_string(v)+"$ "+unit;
    }
};

// ============================================================
//  Прогрессии: один тип — пять сценариев. Все величины целые
//  по построению:
//   0,1) арифметическая, найти n-й член / сумму первых n членов:
//     a_n=a1+(n-1)d, S_n=n(2a1+(n-1)d)/2 — выражение всегда чётно
//     (n(n-1) чётно, 2a1 чётно), значит S_n целое при любых целых
//     a1,d,n;
//   2,3) геометрическая, найти n-й член / сумму: b_n и S_n считаются
//     накоплением по шагам (целые операции), без деления;
//   4) смешанная задача: три числа a1,a2,a3 образуют арифметическую
//      прогрессию; если a2 уменьшить на k (не трогая a1,a3), числа
//      образуют геометрическую прогрессию. Строится от ответа:
//      берём a1 и нечётное r (чтобы a2,k были целыми при любом a1),
//      a2=a1*(r^2+1)/2, k=a1*(r-1)^2/2, a3=2*a2-a1. Тогда
//      (a2-k)=a1*r и a3=a1*r^2, то есть a1,a1*r,a1*r^2 — геометрическая
//      прогрессия со знаменателем r, что и требовалось.
// ============================================================
class progression : public Task {
public:
    int n;
    int story;

    string title() const override { return "Найдите указанную величину:"; }

    progression()
    {
        story=pick_story(5);

        if(story==4)
        {
            static const int rvals[]={-5,-3,3,5};
            int a1=(rand()%6)+1;                 // 1..6
            int r=rvals[rand()%4];
            int a2=a1*(r*r+1)/2;
            int k=a1*(r-1)*(r-1)/2;
            int a3=2*a2-a1;

            quest="Три числа образуют арифметическую прогрессию, первый член которой равен "
                  +to_string(a1)+". Если второй член этой прогрессии уменьшить на "+to_string(k)+
                  ", не изменяя первый и третий члены, то получится геометрическая прогрессия. "
                  "Найдите второй и третий члены арифметической прогрессии.";
            answ="$a_2="+to_string(a2)+",\\ a_3="+to_string(a3)+"$";
            return;
        }

        if(story<2)
        {
            int a1=(rand()%21)-10;              // -10..10
            int d; do { d=(rand()%11)-5; } while(d==0);  // -5..5, не 0
            n=(rand()%13)+3;                     // 3..15
            int an=a1+(n-1)*d;

            if(story==0)
            {
                quest="Арифметическая прогрессия: $a_1="+to_string(a1)+",\\ d="+to_string(d)+"$. "
                      "Найдите $a_{"+to_string(n)+"}$.";
                answ="$a_{"+to_string(n)+"}="+to_string(an)+"$";
            }
            else
            {
                int Sn=n*(2*a1+(n-1)*d)/2;
                quest="Найдите сумму первых "+to_string(n)+" членов арифметической прогрессии: "
                      "$a_1="+to_string(a1)+",\\ d="+to_string(d)+"$.";
                answ="$S_{"+to_string(n)+"}="+to_string(Sn)+"$";
            }
        }
        else
        {
            static const int qvals[]={-3,-2,-1,2,3};
            int b1; do { b1=(rand()%11)-5; } while(b1==0);   // -5..5, не 0
            int q=qvals[rand()%5];
            n=(rand()%4)+3;                      // 3..6

            long long bn=b1, Sn=0, term=b1;
            Sn=term;
            for(int i=1;i<n;i++)
            {
                term*=q;
                Sn+=term;
            }
            bn=term;

            if(story==2)
            {
                quest="Геометрическая прогрессия: $b_1="+to_string(b1)+",\\ q="+to_string(q)+"$. "
                      "Найдите $b_{"+to_string(n)+"}$.";
                answ="$b_{"+to_string(n)+"}="+to_string(bn)+"$";
            }
            else
            {
                quest="Найдите сумму первых "+to_string(n)+" членов геометрической прогрессии: "
                      "$b_1="+to_string(b1)+",\\ q="+to_string(q)+"$.";
                answ="$S_{"+to_string(n)+"}="+to_string(Sn)+"$";
            }
        }
    }
};

// ============================================================
//  Проценты и смеси: классическая задача "отливают и доливают
//  водой дважды". Если каждый раз отливают долю p от объёма и
//  доливают водой, то после двух повторений концентрация падает
//  в (1-p)^2 раз: C0*(1-p)^2=C1, то есть квадратное уравнение
//  (1-p)^2-C1/C0=0 относительно x=1-p.
//  Строится от ответа: берём n и k<n (p=k/n), m — множитель, чтобы
//  всё было целым: C0=n^2*m, C1=m*(n-k)^2. Тогда
//  C0*(1-p)^2 = n^2*m*((n-k)/n)^2 = m*(n-k)^2 = C1 — точное
//  совпадение. Три сюжета (кислота/соль/спирт) на одной арифметике.
// ============================================================
class mixtureproblem : public Task {
public:
    int p;      // искомая доля (в процентах от объёма), отливаемая каждый раз

    string title() const override { return "Решите задачу:"; }

    mixtureproblem()
    {
        static const string liquids_gen[]={"кислоты","соли","спирта"};
        int story=pick_story(3);

        int n=(rand()%2)+4;              // 4..5
        int k=(rand()%(n-1))+1;          // 1..n-1
        int maxm=95/(n*n);
        int m=(rand()%maxm)+1;
        int C0=n*n*m;                    // исходная концентрация, %
        int C1=m*(n-k)*(n-k);            // концентрация после двух замен, %
        p=100*k/n;                       // доля, отливаемая каждый раз, %

        quest="В сосуде находился "+to_string(C0)+"\\%-ный раствор "+liquids_gen[story]+". Из сосуда отлили "
              "некоторую часть раствора, а затем дополнили сосуд водой до первоначального объёма. После "
              "этого такую же часть смеси снова отлили и дополнили водой. Концентрация "+liquids_gen[story]+
              " в растворе стала равна "+to_string(C1)+"\\%. Какая часть раствора (в процентах от объёма) "
              "отливалась каждый раз?";
        answ="$p="+to_string(p)+"\\%$";
    }
};

// ============================================================
//  Конкретная задача: система двух линейных уравнений с двумя
//  неизвестными a1*x+b1*y=c1, a2*x+b2*y=c2. Строится от готового
//  целочисленного решения (x0,y0), коэффициенты подбираются так,
//  чтобы определитель системы был ненулевым (решение единственно).
// ============================================================
class linsystem2 : public Task {
public:
    int maxrandom = scale_range(12);
    int x0, y0;
    int a1, b1, c1;
    int a2, b2, c2;

    string title() const override { return "Решите систему уравнений:"; }

    linsystem2()
    {
        x0=(rand()%maxrandom)-maxrandom/2;
        y0=(rand()%maxrandom)-maxrandom/2;
        do
        {
            do { a1=(rand()%maxrandom)-maxrandom/2; } while(a1==0);
            do { b1=(rand()%maxrandom)-maxrandom/2; } while(b1==0);
            do { a2=(rand()%maxrandom)-maxrandom/2; } while(a2==0);
            do { b2=(rand()%maxrandom)-maxrandom/2; } while(b2==0);
        } while(a1*b2-a2*b1==0);
        c1=a1*x0+b1*y0;
        c2=a2*x0+b2*y0;

        quest="$\\begin{cases}"+term(a1,"x",true)+term(b1,"y",false)+"="+to_string(c1)
             +"\\\\"+term(a2,"x",true)+term(b2,"y",false)+"="+to_string(c2)+"\\end{cases}$";
        answ="$x="+to_string(x0)+",\\ y="+to_string(y0)+"$";
    }
};

// ============================================================
//  Реестр типов задач.
//  Новый тип: написать класс-наследник Task и добавить одну
//  строку register_task<...>("имя") в register_all_tasks().
// ============================================================
using TaskList    = vector<unique_ptr<Task>>;
using TaskFactory = function<unique_ptr<Task>()>;

static const string DEFAULT_TASK = "radical";

map<string, TaskFactory>& task_registry()
{
    static map<string, TaskFactory> reg;
    return reg;
}

template<class T>
void register_task(const string& name)
{
    task_registry()[name] = [] { return unique_ptr<Task>(new T); };
}

void register_all_tasks()
{
    register_task<ubratcoren>("radical");
    register_task<linearequ>("linear");
    register_task<quadraticequ>("quadratic");
    register_task<linsystem2>("linsystem");
    register_task<motionproblem>("motion");
    register_task<workproblem>("work");
    register_task<progression>("progression");
    register_task<mixtureproblem>("mixture");
    // register_task<НовыйТип>("имя");
}

// ============================================================
//  Общие функции вывода (не зависят от типа задачи)
// ============================================================
string latex_escape(const string& s)
{
    string out;
    for(char c: s)
    {
        switch(c)
        {
            case '\\': out+="\\textbackslash{}"; break;
            case '{': out+="\\{"; break;
            case '}': out+="\\}"; break;
            case '$': out+="\\$"; break;
            case '&': out+="\\&"; break;
            case '%': out+="\\%"; break;
            case '#': out+="\\#"; break;
            case '_': out+="\\_"; break;
            case '^': out+="\\^{}"; break;
            case '~': out+="\\~{}"; break;
            default: out+=c;
        }
    }
    return out;
}

string json_escape(const string& s)
{
    string out;
    for(char c: s)
    {
        if(c=='\\') out+="\\\\";
        else if(c=='"') out+="\\\"";
        else out+=c;
    }
    return out;
}

string shell_quote(const string& s)
{
    string out="'";
    for(char c: s)
    {
        if(c=='\'') out+="'\\''";
        else out+=c;
    }
    return out+"'";
}

unsigned int hash_str(const std::string& s) {
    unsigned int h = 0;
    for (char c : s)
        h = h * 131 + static_cast<unsigned char>(c);
    return h;
}

struct TexOptions {
    bool questions   = true;    // печатать условия
    bool answers     = false;   // печатать ответы
    bool big_layout  = true;    // крупный шрифт и широкие поля (режимы tex/pdf)
    bool page_break  = false;   // \newpage между условиями и ответами
};

// Условия: подряд идущие задачи с одним заголовком попадают в один раздел.
// Нумерация сквозная, чтобы совпадать с нумерацией ответов.
void write_questions(ostream& os, const TaskList& tasks)
{
    for(size_t i=0;i<tasks.size();)
    {
        const string head=tasks[i]->title();
        os<<"\\section{"<<head<<"}\n";
        os<<"\\begin{enumerate}\n";
        if(i>0)
            os<<"\\setcounter{enumi}{"<<i<<"}\n";
        for(;i<tasks.size() && tasks[i]->title()==head;i++)
            os<<"\\item{}"<<tasks[i]->quest<<endl;
        os<<"\\end{enumerate}\n";
    }
}

void write_answers(ostream& os, const TaskList& tasks)
{
    os<<"\\section{Ответы:}\n";
    os<<"\\begin{enumerate}\n";
    for(const auto& t: tasks)
        os<<"\\item{}"<<t->answ<<endl;
    os<<"\\end{enumerate}\n";
}

void write_tex(ostream& os, const TaskList& tasks, const string& seed, const TexOptions& opt)
{
    os<<"\\documentclass{article}\n\\usepackage{graphicx}\n\\usepackage[russian]{babel}\n\\usepackage{fancyhdr}\n\\usepackage[T2A]{fontenc}\n\\usepackage[utf8]{inputenc}\n\\usepackage{amsmath}\n";
    if(opt.big_layout)
        os<<"\\textwidth=20 cm\n\\textheight=25 cm\n\\topmargin=-2 cm\n\\oddsidemargin=-2 cm\n";
    os<<"\\begin{document}\n";
    if(opt.big_layout)
        os<<"\\Huge\n";
    os<<"\\pagestyle{fancy}\n\\fancyhead[L]{}\n\\fancyhead[C]{"<<latex_escape(seed)<<"}\n\\fancyhead[R]{}\n";
    if(opt.questions)
        write_questions(os,tasks);
    if(opt.questions && opt.answers && opt.page_break)
        os<<"\\newpage\n";
    if(opt.answers)
        write_answers(os,tasks);
    os<<"\\end{document}\n";
}

bool texoutput(const TaskList& tasks, const string& seed, const string& basename, bool compile_pdf, const TexOptions& opt)
{
    ofstream fout(basename+".tex");
    if(!fout)
    {
        cerr<<"cannot write "<<basename<<".tex"<<endl;
        return false;
    }
    write_tex(fout,tasks,seed,opt);
    fout.close();
    if(compile_pdf)
    {
        size_t slash=basename.find_last_of('/');
        string dir=(slash==string::npos)?".":(slash==0?"/":basename.substr(0,slash));
        string cmd="pdflatex -interaction=nonstopmode -output-directory "+shell_quote(dir)+" "+shell_quote(basename+".tex")+" >/dev/null";
        if(system(cmd.c_str())!=0)
        {
            cerr<<"pdflatex failed for "<<basename<<".tex"<<endl;
            return false;
        }
    }
    return true;
}

void jsonoutput(const TaskList& tasks)
{
    cout<<"[";
    for(size_t i=0;i<tasks.size();i++)
    {
        if(i>0) cout<<",";
        cout<<"{\"quest\":\""<<json_escape(tasks[i]->quest)<<"\",\"answ\":\""<<json_escape(tasks[i]->answ)<<"\"}";
    }
    cout<<"]"<<endl;
}

// ============================================================
//  main
//  Аргументы как раньше: <seed> <count> [json|tex|pdf] [basename] [questions|answers]
//  Дополнительно (необязательно): --type=<имя типа задач>, --list,
//  --difficulty=easy|normal|hard, --stories=0,2,3 (игнорируется
//  типами, которые не поддерживают сюжеты/масштабирование).
// ============================================================
int main(int argc, char** argv) {
    register_all_tasks();

    string typesArg=DEFAULT_TASK;
    vector<string> args;
    for(int i=1;i<argc;i++)
    {
        string s=argv[i];
        if(s.rfind("--type=",0)==0)
            typesArg=s.substr(7);
        else if(s.rfind("--difficulty=",0)==0)
        {
            string d=s.substr(13);
            if(d=="easy") g_difficulty=0;
            else if(d=="hard") g_difficulty=2;
            else g_difficulty=1;
        }
        else if(s.rfind("--stories=",0)==0)
        {
            // формат: type1:0,2;type2:1,3 — группы по типу через ';',
            // внутри группы "тип:список_индексов_через_запятую"
            string spec=s.substr(10);
            size_t pos=0;
            while(pos<spec.size())
            {
                size_t semi=spec.find(';',pos);
                string group=spec.substr(pos,semi==string::npos?string::npos:semi-pos);
                size_t colon=group.find(':');
                if(colon!=string::npos)
                {
                    string tname=group.substr(0,colon);
                    string list=group.substr(colon+1);
                    vector<int> idxs;
                    size_t q=0;
                    while(q<list.size())
                    {
                        size_t comma=list.find(',',q);
                        string tok=list.substr(q,comma==string::npos?string::npos:comma-q);
                        if(!tok.empty())
                            idxs.push_back(stoi(tok));
                        if(comma==string::npos) break;
                        q=comma+1;
                    }
                    g_stories_by_type[tname]=idxs;
                }
                if(semi==string::npos) break;
                pos=semi+1;
            }
        }
        else if(s=="--list")
        {
            for(const auto& kv: task_registry())
                cout<<kv.first<<(kv.first==DEFAULT_TASK?" (default)":"")<<endl;
            return 0;
        }
        else
            args.push_back(s);
    }

    if(args.size()<2)
    {
        cerr<<"usage: program <seed> <count> [json|tex|pdf] [output_basename] [questions|answers] "
               "[--type=name1,name2,...] [--difficulty=easy|normal|hard] [--stories=type1:0,2;type2:1] [--list]"<<endl;
        return 1;
    }

    string seed=args[0];
    int k=0;
    try { k=stoi(args[1]); }
    catch(const exception&) { k=-1; }
    if(k<0)
    {
        cerr<<"count must be a non-negative integer"<<endl;
        return 1;
    }
    string mode = args.size()>2 ? args[2] : "json";
    string basename = args.size()>3 ? args[3] : "output";
    string content = args.size()>4 ? args[4] : "questions";

    // --type= может содержать несколько тем через запятую — задачи
    // распределяются между ними поровну (остаток достаётся первым
    // темам в списке), чтобы можно было собрать контрольную сразу
    // по нескольким темам.
    vector<string> types;
    {
        size_t pos=0;
        while(pos<typesArg.size())
        {
            size_t comma=typesArg.find(',',pos);
            string tok=typesArg.substr(pos,comma==string::npos?string::npos:comma-pos);
            if(!tok.empty())
                types.push_back(tok);
            if(comma==string::npos) break;
            pos=comma+1;
        }
    }
    if(types.empty())
        types.push_back(DEFAULT_TASK);

    vector<TaskFactory> factories;
    for(const auto& t: types)
    {
        auto it=task_registry().find(t);
        if(it==task_registry().end())
        {
            cerr<<"unknown task type: "<<t<<" (use --list)"<<endl;
            return 1;
        }
        factories.push_back(it->second);
    }

    srand(hash_str(seed));
    TaskList tasks;
    int ntypes=(int)factories.size();
    int base=k/ntypes, rem=k%ntypes;
    for(int ti=0; ti<ntypes; ti++)
    {
        g_current_type=types[ti];
        int cnt=base+(ti<rem?1:0);
        for(int i=0;i<cnt;i++)
            tasks.push_back(factories[ti]());
    }

    TexOptions opt;
    opt.questions = (content!="answers");
    opt.answers   = (content=="answers");

    if(mode=="json")
        jsonoutput(tasks);
    else if(mode=="pdf")
        return texoutput(tasks,seed,basename,true,opt)?0:1;
    else if(mode=="tex")
        return texoutput(tasks,seed,basename,false,opt)?0:1;
    else
    {
        // вывод LaTeX в stdout: условия и ответы, ответы с новой страницы
        TexOptions both;
        both.questions=true;
        both.answers=true;
        both.big_layout=false;
        both.page_break=true;
        write_tex(cout,tasks,seed,both);
    }
    return 0;
}