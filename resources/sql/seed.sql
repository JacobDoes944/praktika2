-- =====================================================================
--  Pradiniai duomenys (seed). Failas: resources/sql/seed.sql
--  Sugeneruota pagal 1 etapo kainodaros formules; sumos centais.
--  Data, kuriai paruošti duomenys: 2026-11-30.
--
--  Prisijungimai (slaptažodžiai DB saugomi TIK kaip SHA-256 maiša su druska):
--    admin         / Admin123!  (Administrator)
--    vadybininkas  / Vadyb123!  (Manager)
--    treneris      / Vadyb123!  (Manager)
--    jonas         / Narys123!  (Member)
--    agne          / Narys123!  (Member)
--    mantas        / Narys123!  (Member)
--    greta         / Narys123!  (Member)
--    tomas         / Narys123!  (Member)
--    egle          / Narys123!  (Member)
--    lukas         / Narys123!  (Member)
-- =====================================================================

-- 10 narių. Testams: Tomas – pažyma galiojo iki vakar (T2), Eglė – Suspended (T2),
-- Darius – dar neįvesta sveikatos pažyma, Ieva – Blocked.
INSERT INTO Members (Id, FirstName, LastName, Email, Phone, BirthDate, HealthCertValidUntil, Status, RegisteredAt) VALUES
    (1, 'Jonas', 'Petraitis', 'jonas.petraitis@gmail.com', '+37061234501', '1995-03-14', '2027-06-30', 'Active', '2023-01-10'),
    (2, 'Agnė', 'Kazlauskaitė', 'agne.kazlauskaite@gmail.com', '+37061234502', '1998-07-22', '2027-03-31', 'Active', '2024-02-05'),
    (3, 'Mantas', 'Jankauskas', 'mantas.jankauskas@yahoo.com', '+37061234503', '1989-11-02', '2026-12-31', 'Active', '2022-09-01'),
    (4, 'Greta', 'Stankevičiūtė', 'greta.stank@stud.viko.lt', '+37061234504', '2001-05-17', '2027-09-30', 'Active', '2025-01-15'),
    (5, 'Tomas', 'Vasiliauskas', 'tomas.vasiliauskas@gmail.com', '+37061234505', '1992-01-30', '2026-11-29', 'Active', '2024-05-20'),
    (6, 'Eglė', 'Žukauskaitė', 'egle.zukauskaite@gmail.com', '+37061234506', '1996-09-09', '2027-12-31', 'Suspended', '2023-11-11'),
    (7, 'Lukas', 'Butkus', 'lukas.butkus@outlook.com', '+37061234507', '2004-12-03', '2027-05-31', 'Active', '2025-08-01'),
    (8, 'Rūta', 'Paulauskienė', 'ruta.paulauskiene@gmail.com', '+37061234508', '1985-04-25', '2027-02-28', 'Active', '2021-03-03'),
    (9, 'Darius', 'Urbonas', 'darius.urbonas@gmail.com', '+37061234509', '1978-08-08', NULL, 'Active', '2026-11-20'),
    (10, 'Ieva', 'Navickaitė', 'ieva.navickaite@gmail.com', '+37061234510', '1999-02-14', '2027-08-31', 'Blocked', '2022-06-06');

-- 10 naudotojų: 1 administratorius, 2 vadybininkai, 7 nariai
INSERT INTO Users (Id, Username, PasswordHash, PasswordSalt, Role, MemberId, IsActive) VALUES
    (1, 'admin', 'aa111fa617a9b3c880b042d8a4067863721b1bac93b80b53a83c65d35d7bcc43', '84b71c28845634d310bda6516f668b47', 'Administrator', NULL, 1),
    (2, 'vadybininkas', 'f2668add4c8b31fb34c9a202eef70045bae40293d91d94f8f5879f05527ec862', 'da866f9011d5896e53b4e298558d07c3', 'Manager', NULL, 1),
    (3, 'treneris', '59f8798f7f1de102eb958f31f7c6868d1e9d1c9705146b0d28af2f89dda412b7', '44e6fece11b0249b09941a0955a79fd3', 'Manager', NULL, 1),
    (4, 'jonas', '902dfa3a897edcddac636c155f4ce828433d0b6ddede784db5f5333d6d487c5c', 'd2d4661df781a37e1bbfd3ad2d94973e', 'Member', 1, 1),
    (5, 'agne', '56ab108d6255cf6a71e88237ebb06daea2023ebc9f2ab2bb1d1084569951fceb', '00e6e2812bb67cfca7ba2ad81b3f5ec4', 'Member', 2, 1),
    (6, 'mantas', '742f97c2000327fb77a9725a02a2f256e70f97f1ed44be2cf3e0504d8b4f720c', 'f9cddc3347d71f3bb662e40b4b522270', 'Member', 3, 1),
    (7, 'greta', '6bc469c5744f384827b294f71f6dfa98ca2fb44bf6de0a8ea0ebbf72a39b69cb', '0f815e600c407194b27698ad237fafc2', 'Member', 4, 1),
    (8, 'tomas', '6288cd50c34e566ce28808c586ac4b5905909dfb9d64e7d81975d91304d9766a', '42849ed8bc1957d55fb73a9a593c8431', 'Member', 5, 1),
    (9, 'egle', 'dd7b515c20baf80794891fdeedd250f0dc6d26f1ba6dd036d0e1449531a66197', 'db25c6c2bf239b2de8fb532fc8fd9ebd', 'Member', 6, 1),
    (10, 'lukas', '3546ede28d1674429e2d686ae742fd91a4bfb4c997f4a7e4d271b7a6e6a83b6f', '5418d377d44edc5bc5cff64a0cd657b6', 'Member', 7, 1);

-- 10 narystės planų (3 tipai). Kaina: Monthly – už 30 d., Annual – už 365 d., DayPass – už dieną
INSERT INTO MembershipPlans (Id, Name, Type, BasePriceCents, Description, IsActive) VALUES
    (1, 'Mėnesio Standartas', 'Monthly', 3500, 'Treniruoklių salė visą dieną', 1),
    (2, 'Mėnesio Premium', 'Monthly', 5500, 'Salė, grupinės treniruotės ir baseinas', 1),
    (3, 'Mėnesio Studentų', 'Monthly', 2500, 'Tik su galiojančiu studento pažymėjimu', 1),
    (4, 'Mėnesio Rytinis', 'Monthly', 2900, 'Lankymas iki 12:00', 1),
    (5, 'Metinis Standartas', 'Annual', 35000, 'Treniruoklių salė 12 mėnesių', 1),
    (6, 'Metinis Premium', 'Annual', 55000, 'Visos zonos 12 mėnesių', 1),
    (7, 'Metinis Senjorų', 'Annual', 24000, 'Nuo 65 metų', 1),
    (8, 'Dienos bilietas', 'DayPass', 800, 'Vienkartinis apsilankymas', 1),
    (9, 'Savaitgalio bilietas', 'DayPass', 700, 'Galioja šeštadienį ir sekmadienį', 1),
    (10, 'Mėnesio Vakarinis', 'Monthly', 3000, 'Lankymas po 18:00 (nebeparduodamas)', 0);

-- 8 papildomos paslaugos (kaina už dieną)
INSERT INTO Services (Id, Name, Description, PricePerDayCents) VALUES
    (1, 'Sauna', 'Pirtis ir garinė', 80),
    (2, 'Asmeninis treneris', 'Individualios treniruotės', 300),
    (3, 'Spintelė', 'Asmeninė rakinama spintelė', 30),
    (4, 'Rankšluostis', 'Švarus rankšluostis kiekvieną apsilankymą', 20),
    (5, 'Grupinės treniruotės', 'Joga, pilatesas, spinning', 150),
    (6, 'Baseinas', '25 m baseinas', 120),
    (7, 'Mitybos konsultacijos', 'Mitybos specialisto konsultacijos', 100),
    (8, 'Masažas', 'Sportinis masažas', 250);

-- 10 narysčių: 4 aktyvios, 5 užbaigtos, 1 atšaukta. Komentare – kaip gauta preliminari kaina.
INSERT INTO Subscriptions (Id, MemberId, PlanId, CreatedByUserId, StartDate, EndDate, Status, PreliminaryPriceCents, PaidDate, ActualEndDate, LateFeeCents, DiscountCents, FinalPriceCents) VALUES
    -- #1: Metinis Standartas (Annual), 365 d.: planas 350.00 + paslaugos 233.60 = 583.60 €
    (1, 1, 5, 2, '2026-01-01', '2027-01-01', 'Active', 58360, NULL, NULL, 0, 0, NULL),
    -- #2: Mėnesio Standartas (Monthly), 30 d.: planas 35.00 + paslaugos 15.00 = 50.00 €
    (2, 2, 1, 2, '2026-11-15', '2026-12-15', 'Active', 5000, NULL, NULL, 0, 0, NULL),
    -- #3: Mėnesio Premium (Monthly), 90 d.: planas 165.00 + paslaugos 288.00 = 453.00 €
    (3, 3, 2, 2, '2026-10-01', '2026-12-30', 'Active', 45300, NULL, NULL, 0, 0, NULL),
    -- #4: Mėnesio Studentų (Monthly), 30 d.: planas 25.00 + paslaugos 45.00 = 70.00 €; delspinigiai 0.00, nuolaida 0.00, galutinė 70.00
    (4, 4, 3, 3, '2026-09-01', '2026-10-01', 'Completed', 7000, '2026-09-05', '2026-10-01', 0, 0, 7000),
    -- #5: Mėnesio Studentų (Monthly), 60 d.: planas 50.00 + paslaugos 90.00 = 140.00 €; delspinigiai 2.80, nuolaida 0.00, galutinė 142.80
    (5, 4, 3, 3, '2026-10-01', '2026-11-30', 'Completed', 14000, '2026-10-12', '2026-11-30', 280, 0, 14280),
    -- #6: Dienos bilietas (DayPass), 2 d.: planas 16.00 + paslaugos 0.40 = 16.40 €; delspinigiai 0.00, nuolaida 0.00, galutinė 16.40
    (6, 7, 8, 3, '2026-11-28', '2026-11-30', 'Completed', 1640, '2026-11-28', '2026-11-30', 0, 0, 1640),
    -- #7: Metinis Premium (Annual), 365 d.: planas 550.00 + paslaugos 438.00 = 988.00 €
    (7, 8, 6, 2, '2025-12-01', '2026-12-01', 'Active', 98800, NULL, NULL, 0, 0, NULL),
    -- #8: Mėnesio Premium (Monthly), 90 d.: planas 165.00 + paslaugos 0.00 = 165.00 €; delspinigiai 9.90, nuolaida 8.25, galutinė 166.65
    (8, 8, 2, 2, '2025-09-01', '2025-11-30', 'Completed', 16500, '2025-09-20', '2025-11-30', 990, 825, 16665),
    -- #9: Mėnesio Standartas (Monthly), 30 d.: planas 35.00 + paslaugos 9.00 = 44.00 €
    (9, 7, 1, 2, '2026-12-01', '2026-12-31', 'Cancelled', 4400, NULL, NULL, 0, 0, 0),
    -- #10: Savaitgalio bilietas (DayPass), 2 d.: planas 14.00 + paslaugos 1.60 = 15.60 €; delspinigiai 0.00, nuolaida 0.78, galutinė 14.82
    (10, 1, 9, 3, '2025-12-06', '2025-12-08', 'Completed', 1560, '2025-12-06', '2025-12-08', 0, 78, 1482);

-- Narysčių paslaugos (suma už visą laikotarpį; metinėms – su 20 % nuolaida)
INSERT INTO SubscriptionServices (SubscriptionId, ServiceId, PriceCents) VALUES
    (1, 1, 23360),
    (2, 3, 900),
    (2, 4, 600),
    (3, 2, 27000),
    (3, 4, 1800),
    (4, 5, 4500),
    (5, 5, 9000),
    (6, 4, 40),
    (7, 6, 35040),
    (7, 3, 8760),
    (9, 3, 900),
    (10, 1, 160);

-- Keli audito įrašai (plėtra)
INSERT INTO AuditLog (UserId, Action, Entity, EntityId, Details, CreatedAt) VALUES
    (1, 'SEED', 'Database', NULL, 'Sukurti pradiniai duomenys', '2026-11-30 08:00:00'),
    (2, 'CREATE_SUBSCRIPTION', 'Subscription', 2, 'Agnė Kazlauskaitė, Mėnesio Standartas', '2026-11-15 10:12:00'),
    (3, 'COMPLETE_SUBSCRIPTION', 'Subscription', 6, 'Galutinė suma 16,40 €', '2026-11-30 09:30:00');
