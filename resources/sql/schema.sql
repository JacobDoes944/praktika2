-- =====================================================================
--  Sporto klubo narystės valdymo sistema – duomenų bazės schema (SQLite)
--  Failas: resources/sql/schema.sql
--  Paleidžia DatabaseManager pirmą kartą sukūrus DB failą.
--
--  Susitarimai:
--   * Datos saugomos tekstu 'YYYY-MM-DD' (ISO). Toks tekstas lyginasi
--     teisingai, todėl veikia CHECK (EndDate > StartDate).
--   * Pinigai saugomi INTEGER centais (3500 = 35,00 €) – be apvalinimo klaidų.
--   * Narystės laikotarpis yra [StartDate; EndDate): EndDate – pirmoji diena,
--     kai narystė nebegalioja.
--   * Išoriniai raktai SQLite veikia tik su PRAGMA foreign_keys = ON
--     (įjungia DatabaseManager kiekvienam prisijungimui).
--   * Kiekvienas sakinys baigiasi ';'. Trigeriai baigiasi 'END;'.
-- =====================================================================

-- ---------------------------------------------------------------------
-- 1. Members – klubo nariai
-- ---------------------------------------------------------------------
CREATE TABLE Members (
    Id                   INTEGER PRIMARY KEY AUTOINCREMENT,
    FirstName            TEXT    NOT NULL CHECK (length(trim(FirstName)) >= 2),
    LastName             TEXT    NOT NULL CHECK (length(trim(LastName)) >= 2),
    Email                TEXT    NOT NULL UNIQUE COLLATE NOCASE
                                 CHECK (Email LIKE '_%@_%._%'),
    Phone                TEXT    NOT NULL CHECK (length(Phone) BETWEEN 8 AND 16),
    BirthDate            TEXT    NOT NULL CHECK (date(BirthDate) IS NOT NULL),
    HealthCertValidUntil TEXT    NULL     CHECK (HealthCertValidUntil IS NULL
                                                 OR date(HealthCertValidUntil) IS NOT NULL),
    Status               TEXT    NOT NULL DEFAULT 'Active'
                                 CHECK (Status IN ('Active', 'Suspended', 'Blocked')),
    RegisteredAt         TEXT    NOT NULL DEFAULT (date('now'))
);

-- ---------------------------------------------------------------------
-- 2. Users – prisijungimo paskyros (3 rolės)
--    Nario paskyra privalo būti susieta su Members įrašu,
--    administratoriaus ir vadybininko – ne.
-- ---------------------------------------------------------------------
CREATE TABLE Users (
    Id           INTEGER PRIMARY KEY AUTOINCREMENT,
    Username     TEXT    NOT NULL UNIQUE COLLATE NOCASE
                         CHECK (length(Username) BETWEEN 3 AND 30),
    PasswordHash TEXT    NOT NULL CHECK (length(PasswordHash) = 64),
    PasswordSalt TEXT    NOT NULL CHECK (length(PasswordSalt) >= 16),
    Role         TEXT    NOT NULL CHECK (Role IN ('Administrator', 'Manager', 'Member')),
    MemberId     INTEGER NULL UNIQUE
                         REFERENCES Members(Id) ON DELETE RESTRICT,
    IsActive     INTEGER NOT NULL DEFAULT 1 CHECK (IsActive IN (0, 1)),
    CreatedAt    TEXT    NOT NULL DEFAULT (datetime('now')),
    CHECK ((Role = 'Member') = (MemberId IS NOT NULL))
);

-- ---------------------------------------------------------------------
-- 3. MembershipPlans – narystės planai (skaidrėse: Vehicles)
--    Type nurodo, kuri C++ klasė bus sukurta (Monthly/Annual/DayPass).
-- ---------------------------------------------------------------------
CREATE TABLE MembershipPlans (
    Id             INTEGER PRIMARY KEY AUTOINCREMENT,
    Name           TEXT    NOT NULL UNIQUE COLLATE NOCASE
                           CHECK (length(trim(Name)) >= 2),
    Type           TEXT    NOT NULL CHECK (Type IN ('Monthly', 'Annual', 'DayPass')),
    BasePriceCents INTEGER NOT NULL CHECK (BasePriceCents > 0),
    Description    TEXT    NULL,
    IsActive       INTEGER NOT NULL DEFAULT 1 CHECK (IsActive IN (0, 1))
);

-- ---------------------------------------------------------------------
-- 4. Services – papildomos paslaugos (kaina už dieną)
-- ---------------------------------------------------------------------
CREATE TABLE Services (
    Id               INTEGER PRIMARY KEY AUTOINCREMENT,
    Name             TEXT    NOT NULL UNIQUE COLLATE NOCASE
                             CHECK (length(trim(Name)) >= 2),
    Description      TEXT    NULL,
    PricePerDayCents INTEGER NOT NULL CHECK (PricePerDayCents > 0),
    IsActive         INTEGER NOT NULL DEFAULT 1 CHECK (IsActive IN (0, 1))
);

-- ---------------------------------------------------------------------
-- 5. Subscriptions – konkretaus nario narystės (skaidrėse: Rentals)
-- ---------------------------------------------------------------------
CREATE TABLE Subscriptions (
    Id                    INTEGER PRIMARY KEY AUTOINCREMENT,
    MemberId              INTEGER NOT NULL REFERENCES Members(Id)         ON DELETE RESTRICT,
    PlanId                INTEGER NOT NULL REFERENCES MembershipPlans(Id) ON DELETE RESTRICT,
    CreatedByUserId       INTEGER NOT NULL REFERENCES Users(Id)           ON DELETE RESTRICT,
    StartDate             TEXT    NOT NULL CHECK (date(StartDate) IS NOT NULL),
    EndDate               TEXT    NOT NULL CHECK (date(EndDate) IS NOT NULL),
    Status                TEXT    NOT NULL DEFAULT 'Active'
                                  CHECK (Status IN ('Active', 'Completed', 'Cancelled')),
    PreliminaryPriceCents INTEGER NOT NULL CHECK (PreliminaryPriceCents > 0),
    PaidDate              TEXT    NULL,
    ActualEndDate         TEXT    NULL,
    LateFeeCents          INTEGER NOT NULL DEFAULT 0 CHECK (LateFeeCents >= 0),
    DiscountCents         INTEGER NOT NULL DEFAULT 0 CHECK (DiscountCents >= 0),
    FinalPriceCents       INTEGER NULL CHECK (FinalPriceCents IS NULL OR FinalPriceCents >= 0),
    CreatedAt             TEXT    NOT NULL DEFAULT (datetime('now')),

    -- Pagrindinis datų apribojimas (skaidrė: „Nuomos EndDate > StartDate“)
    CHECK (EndDate > StartDate),
    -- Užbaigimo data negali būti ankstesnė už pradžią (skaidrėse: rida ne mažesnė už pradinę)
    CHECK (ActualEndDate IS NULL OR (ActualEndDate >= StartDate AND ActualEndDate <= EndDate)),
    -- Užbaigta narystė privalo turėti apmokėjimo datą ir galutinę sumą
    CHECK (Status <> 'Completed'
           OR (PaidDate IS NOT NULL AND ActualEndDate IS NOT NULL AND FinalPriceCents IS NOT NULL)),
    -- Atšaukta narystė kainuoja 0
    CHECK (Status <> 'Cancelled' OR FinalPriceCents = 0)
);

-- ---------------------------------------------------------------------
-- 6. SubscriptionServices – N:M ryšys tarp narysčių ir paslaugų
--    PriceCents – paslaugos suma už visą laikotarpį SUDARYMO METU,
--    kad vėlesnis kainos pakeitimas nepakeistų senų sutarčių.
-- ---------------------------------------------------------------------
CREATE TABLE SubscriptionServices (
    SubscriptionId INTEGER NOT NULL REFERENCES Subscriptions(Id) ON DELETE CASCADE,
    ServiceId      INTEGER NOT NULL REFERENCES Services(Id)      ON DELETE RESTRICT,
    PriceCents     INTEGER NOT NULL CHECK (PriceCents >= 0),
    PRIMARY KEY (SubscriptionId, ServiceId)
);

-- ---------------------------------------------------------------------
-- 7. AuditLog – audito įrašai (plėtra)
-- ---------------------------------------------------------------------
CREATE TABLE AuditLog (
    Id        INTEGER PRIMARY KEY AUTOINCREMENT,
    UserId    INTEGER NULL REFERENCES Users(Id) ON DELETE SET NULL,
    Action    TEXT    NOT NULL,
    Entity    TEXT    NOT NULL,
    EntityId  INTEGER NULL,
    Details   TEXT    NULL,
    CreatedAt TEXT    NOT NULL DEFAULT (datetime('now'))
);

-- ---------------------------------------------------------------------
-- Indeksai – greitesnei paieškai ir persidengimo patikrai
-- ---------------------------------------------------------------------
CREATE INDEX IX_Subscriptions_Member_Status ON Subscriptions(MemberId, Status);
CREATE INDEX IX_Subscriptions_Dates         ON Subscriptions(StartDate, EndDate);
CREATE INDEX IX_Subscriptions_PaidDate      ON Subscriptions(PaidDate);
CREATE INDEX IX_AuditLog_CreatedAt          ON AuditLog(CreatedAt);

-- ---------------------------------------------------------------------
-- Trigeriai: persidengiančių AKTYVIŲ narysčių draudimas DB lygyje.
-- Du laikotarpiai [s1; e1) ir [s2; e2) kertasi, kai s1 < e2 IR s2 < e1.
-- Ta pati taisyklė tikrinama ir C++ domene (DateRange::overlaps),
-- o čia – paskutinė apsauga, jei kas nors bandytų apeiti programą.
-- ---------------------------------------------------------------------
CREATE TRIGGER trg_Subscriptions_NoOverlap_Insert
BEFORE INSERT ON Subscriptions
WHEN NEW.Status = 'Active'
BEGIN
    SELECT RAISE(ABORT, 'OVERLAP: narys jau turi aktyvią narystę šiam laikotarpiui')
    WHERE EXISTS (
        SELECT 1 FROM Subscriptions s
        WHERE s.MemberId  = NEW.MemberId
          AND s.Status    = 'Active'
          AND s.StartDate < NEW.EndDate
          AND NEW.StartDate < s.EndDate
    );
END;

CREATE TRIGGER trg_Subscriptions_NoOverlap_Update
BEFORE UPDATE OF MemberId, StartDate, EndDate, Status ON Subscriptions
WHEN NEW.Status = 'Active'
BEGIN
    SELECT RAISE(ABORT, 'OVERLAP: narys jau turi aktyvią narystę šiam laikotarpiui')
    WHERE EXISTS (
        SELECT 1 FROM Subscriptions s
        WHERE s.MemberId  = NEW.MemberId
          AND s.Id       <> NEW.Id
          AND s.Status    = 'Active'
          AND s.StartDate < NEW.EndDate
          AND NEW.StartDate < s.EndDate
    );
END;
