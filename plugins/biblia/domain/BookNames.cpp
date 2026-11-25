#include "BookNames.h"

#include <QHash>

namespace fourclip::biblia::BookNames {

namespace {

const QHash<QString, QString> &table()
{
    static const QHash<QString, QString> Abbreviations{
        {QStringLiteral("GEN"), QStringLiteral("Gn")},  {QStringLiteral("EXO"), QStringLiteral("Êx")},
        {QStringLiteral("LEV"), QStringLiteral("Lv")},  {QStringLiteral("NUM"), QStringLiteral("Nm")},
        {QStringLiteral("DEU"), QStringLiteral("Dt")},  {QStringLiteral("JOS"), QStringLiteral("Js")},
        {QStringLiteral("JDG"), QStringLiteral("Jz")},  {QStringLiteral("RUT"), QStringLiteral("Rt")},
        {QStringLiteral("1SA"), QStringLiteral("1Sm")}, {QStringLiteral("2SA"), QStringLiteral("2Sm")},
        {QStringLiteral("1KI"), QStringLiteral("1Rs")}, {QStringLiteral("2KI"), QStringLiteral("2Rs")},
        {QStringLiteral("1CH"), QStringLiteral("1Cr")}, {QStringLiteral("2CH"), QStringLiteral("2Cr")},
        {QStringLiteral("EZR"), QStringLiteral("Ed")},  {QStringLiteral("NEH"), QStringLiteral("Ne")},
        {QStringLiteral("EST"), QStringLiteral("Et")},  {QStringLiteral("JOB"), QStringLiteral("Jó")},
        {QStringLiteral("PSA"), QStringLiteral("Sl")},  {QStringLiteral("PRO"), QStringLiteral("Pv")},
        {QStringLiteral("ECC"), QStringLiteral("Ec")},  {QStringLiteral("SNG"), QStringLiteral("Ct")},
        {QStringLiteral("ISA"), QStringLiteral("Is")},  {QStringLiteral("JER"), QStringLiteral("Jr")},
        {QStringLiteral("LAM"), QStringLiteral("Lm")},  {QStringLiteral("EZK"), QStringLiteral("Ez")},
        {QStringLiteral("DAN"), QStringLiteral("Dn")},  {QStringLiteral("HOS"), QStringLiteral("Os")},
        {QStringLiteral("JOL"), QStringLiteral("Jl")},  {QStringLiteral("AMO"), QStringLiteral("Am")},
        {QStringLiteral("OBA"), QStringLiteral("Ob")},  {QStringLiteral("JON"), QStringLiteral("Jn")},
        {QStringLiteral("MIC"), QStringLiteral("Mq")},  {QStringLiteral("NAM"), QStringLiteral("Na")},
        {QStringLiteral("HAB"), QStringLiteral("Hc")},  {QStringLiteral("ZEP"), QStringLiteral("Sf")},
        {QStringLiteral("HAG"), QStringLiteral("Ag")},  {QStringLiteral("ZEC"), QStringLiteral("Zc")},
        {QStringLiteral("MAL"), QStringLiteral("Ml")},  {QStringLiteral("MAT"), QStringLiteral("Mt")},
        {QStringLiteral("MRK"), QStringLiteral("Mc")},  {QStringLiteral("LUK"), QStringLiteral("Lc")},
        {QStringLiteral("JHN"), QStringLiteral("Jo")},  {QStringLiteral("ACT"), QStringLiteral("At")},
        {QStringLiteral("ROM"), QStringLiteral("Rm")},  {QStringLiteral("1CO"), QStringLiteral("1Co")},
        {QStringLiteral("2CO"), QStringLiteral("2Co")}, {QStringLiteral("GAL"), QStringLiteral("Gl")},
        {QStringLiteral("EPH"), QStringLiteral("Ef")},  {QStringLiteral("PHP"), QStringLiteral("Fp")},
        {QStringLiteral("COL"), QStringLiteral("Cl")},  {QStringLiteral("1TH"), QStringLiteral("1Ts")},
        {QStringLiteral("2TH"), QStringLiteral("2Ts")}, {QStringLiteral("1TI"), QStringLiteral("1Tm")},
        {QStringLiteral("2TI"), QStringLiteral("2Tm")}, {QStringLiteral("TIT"), QStringLiteral("Tt")},
        {QStringLiteral("PHM"), QStringLiteral("Fm")},  {QStringLiteral("HEB"), QStringLiteral("Hb")},
        {QStringLiteral("JAS"), QStringLiteral("Tg")},  {QStringLiteral("1PE"), QStringLiteral("1Pe")},
        {QStringLiteral("2PE"), QStringLiteral("2Pe")}, {QStringLiteral("1JN"), QStringLiteral("1Jo")},
        {QStringLiteral("2JN"), QStringLiteral("2Jo")}, {QStringLiteral("3JN"), QStringLiteral("3Jo")},
        {QStringLiteral("JUD"), QStringLiteral("Jd")},  {QStringLiteral("REV"), QStringLiteral("Ap")},
    };
    return Abbreviations;
}

} // namespace

QString abbreviationOf(const QString &code)
{
    return table().value(code);
}

QString abbreviation(const Book &book)
{
    const QString found = abbreviationOf(book.code);
    return found.isEmpty() ? book.name : found;
}

} // namespace fourclip::biblia::BookNames
