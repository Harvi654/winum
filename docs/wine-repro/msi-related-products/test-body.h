static void create_related_product(const char *name, const char *code, const char *version, const char *package)
{
    static const char fmt[] =
        "Property\tValue\n"
        "s72\tl0\n"
        "Property\tProperty\n"
        "INSTALLLEVEL\t3\n"
        "Manufacturer\tWine\n"
        "ProductCode\t%s\n"
        "ProductLanguage\t1033\n"
        "ProductName\tMSITEST\n"
        "ProductVersion\t%s\n"
        "UpgradeCode\t{0D7E8F5C-6A0B-4B3E-9A55-8C6B4D0F7E10}\n"
        "MSIFASTINSTALL\t1\n";
    msi_table tables[ARRAY_SIZE(frp_tables)];
    char data[512];

    memcpy(tables, frp_tables, sizeof(frp_tables));
    tables[ARRAY_SIZE(tables) - 1].data = data;
    tables[ARRAY_SIZE(tables) - 1].size = sprintf(data, fmt, code, version) + 1;
    /* packages with the same package code are the same package for Windows */
    create_database_wordcount(name, tables, ARRAY_SIZE(tables), 100, 0, ";1033", package);
}

/* the names in the registry start with the reversed first group of the code */
static const struct
{
    const char *file, *code, *version, *package;
}
related_products[] =
{
    {"related0.msi", "{1D7E8F50-6A0B-4B3E-9A55-8C6B4D0F7E11}", "33.5.1",
     "{6C1B9E30-52D4-4E0B-8F0B-3A7E2B9C4D10}"},
    {"related1.msi", "{1D7E8F55-6A0B-4B3E-9A55-8C6B4D0F7E12}", "34.111.11",
     "{6C1B9E31-52D4-4E0B-8F0B-3A7E2B9C4D10}"},
    {"related2.msi", "{1D7E8F5A-6A0B-4B3E-9A55-8C6B4D0F7E13}", "33.5.1",
     "{6C1B9E32-52D4-4E0B-8F0B-3A7E2B9C4D10}"},
    {"related3.msi", "{1D7E8F5F-6A0B-4B3E-9A55-8C6B4D0F7E14}", "35.255.7",
     "{6C1B9E33-52D4-4E0B-8F0B-3A7E2B9C4D10}"},
    {"related4.msi", "{1D7E8F52-6A0B-4B3E-9A55-8C6B4D0F7E15}", "36.300.5", /* 37.44.5 */
     "{6C1B9E34-52D4-4E0B-8F0B-3A7E2B9C4D10}"},
    {"related5.msi", "{1D7E8F5D-6A0B-4B3E-9A55-8C6B4D0F7E16}", "200.1.1",
     "{6C1B9E35-52D4-4E0B-8F0B-3A7E2B9C4D10}"},
};

static UINT find_related_products(const char *min, const char *max, UINT attributes)
{
    static const char upgrade_fmt[] =
        "UpgradeCode\tVersionMin\tVersionMax\tLanguage\tAttributes\tRemove\tActionProperty\n"
        "s38\tS20\tS20\tS255\ti4\tS255\ts72\n"
        "Upgrade\tUpgradeCode\tVersionMin\tVersionMax\tLanguage\tAttributes\n"
        "{0D7E8F5C-6A0B-4B3E-9A55-8C6B4D0F7E10}\t%s\t%s\t\t%u\t\tRELATED\n";
    msi_table tables[ARRAY_SIZE(frp_tables)];
    char data[512], path[MAX_PATH], prop[256];
    UINT r, i, found = 0;
    MSIHANDLE package;
    DWORD size;

    memcpy(tables, frp_tables, sizeof(frp_tables));
    for (i = 0; i < ARRAY_SIZE(tables); i++) if (tables[i].data == frp_upgrade_dat) break;
    tables[i].data = data;
    tables[i].size = sprintf(data, upgrade_fmt, min, max, attributes | msidbUpgradeAttributesOnlyDetect) + 1;
    create_database_wordcount(msifile, tables, ARRAY_SIZE(tables), 100, 0, ";1033",
                              "{6C1B9E3F-52D4-4E0B-8F0B-3A7E2B9C4D10}");

    sprintf(path, "%s\\%s", CURR_DIR, msifile);
    r = MsiOpenPackageA(path, &package);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    r = MsiDoActionA(package, "FindRelatedProducts");
    ok(r == ERROR_SUCCESS, "got %u\n", r);

    size = sizeof(prop);
    prop[0] = 0;
    r = MsiGetPropertyA(package, "RELATED", prop, &size);
    ok(r == ERROR_SUCCESS, "got %u\n", r);
    for (i = 0; i < ARRAY_SIZE(related_products); i++)
        if (strstr(prop, related_products[i].code)) found |= 1u << i;

    MsiCloseHandle(package);
    DeleteFileA(msifile);
    return found;
}

static void test_related_products(void)
{
    static const struct
    {
        const char *min, *max;
        UINT attributes;
        UINT found; /* one bit for each product */
    }
    tests[] =
    {
        {"34.0.0", "34.110.9999", msidbUpgradeAttributesVersionMaxInclusive, 0},
        {"34.0.0", "34.111.11", msidbUpgradeAttributesVersionMaxInclusive, 2},
        {"34.0.0", "34.111.11", 0, 0},
        {"34.111.11", "34.112.0", 0, 0},
        {"34.111.11", "34.112.0", msidbUpgradeAttributesVersionMinInclusive, 2},
        {"34.0.0", "34.255.9999", 0, 2},
        /* 8, 8 and 16 bits; what does not fit is combined with the number before it:
         * 34.260.0 is 35.4.0, 34.9999.9999 is 39.15.9999 and 35.256.0 is 35.0.0 */
        {"34.0.0", "34.256.0", 0, 0x2},
        {"34.0.0", "34.260.0", 0, 0x2},
        {"34.0000.0000", "34.9999.9999", 0, 0x1a},
        {"34.300.0", "34.9999.9999", 0, 0x18},
        {"35.0.0", "35.256.0", 0, 0},
        {"35.255.6", "35.256.0", 0, 0},
        {"35.256.0", "35.9999.9999", msidbUpgradeAttributesVersionMinInclusive, 0x18},
        {"34.0.0", "34.110.65548", 0, 0x2},
        {"34.0.0", "34.110.131072", 0, 0},
        {"34.0.0", "290.111.12", 0, 0x2},
        {"37.44.0", "37.45.0", 0, 0x10},
        {"36.0.0", "37.0.0", 0, 0},
        /* more than one product with the upgrade code */
        {"33.0.0", "34.0.0", 0, 5},
        {"33.0.0", "34.9999.9999", 0, 0x1f},
        {"33.0.0", "", 0, 0x3f},
        {"128.0.0", "", 0, 0x20},
        {"", "34.0.0", 0, 5},
    };
    UINT r, i, j, found, installed = 0;

    if (!is_process_elevated())
    {
        skip("process is limited\n");
        return;
    }

    create_test_files();
    create_file("msitest\\product.txt", 1000);
    MsiSetInternalUI(INSTALLUILEVEL_NONE, NULL);

    for (i = 0; i < ARRAY_SIZE(related_products); i++)
    {
        create_related_product(related_products[i].file, related_products[i].code, related_products[i].version,
                               related_products[i].package);
        r = MsiInstallProductA(related_products[i].file, NULL);
        ok(r == ERROR_SUCCESS, "%s: got %u\n", related_products[i].file, r);
        if (r) goto done;
        installed++;
    }

    for (j = 0; j < ARRAY_SIZE(tests); j++)
    {
        winetest_push_context("%s to %s, %#x", tests[j].min, tests[j].max, tests[j].attributes);
        found = find_related_products(tests[j].min, tests[j].max, tests[j].attributes);
        ok(found == tests[j].found, "expected %#x, got %#x\n", tests[j].found, found);
        winetest_pop_context();
    }

done:
    /* the other products with the upgrade code stay registered */
    for (i = 0; i < installed; i++)
    {
        r = MsiInstallProductA(related_products[i].file, "REMOVE=ALL");
        ok(r == ERROR_SUCCESS, "%s: got %u\n", related_products[i].file, r);
        if (installed < ARRAY_SIZE(related_products)) continue;
        found = find_related_products("33.0.0", "", 0);
        ok(found == (1u << ARRAY_SIZE(related_products)) - (2u << i), "%u removed: got %#x\n", i + 1, found);
    }
    for (i = 0; i < ARRAY_SIZE(related_products); i++) DeleteFileA(related_products[i].file);
    ok(!delete_pf("msitest\\product.txt", TRUE), "file not removed\n");
    ok(!delete_pf("msitest", FALSE), "directory not removed\n");
    DeleteFileA("msitest\\product.txt");
    delete_test_files();
    DeleteFileA(msifile);
}
